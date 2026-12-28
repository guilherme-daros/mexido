// EXI to XML.

#include <format>
#include <ranges>
#include <set>

#include "codec/codec_state.hpp"
#include "compression/channels.hpp"
#include "compression/deflate.hpp"

namespace mexido {
namespace {

/// Thrown when a name without namespace must be written where there is a default namespace.
struct default_namespace_in_the_way {};

/// Thrown when a prefix that was made up has another meaning in the document: none.

/// Compressed EXI has values behind the structure that they belong to, so the document is read twice:
/// first just to collect the values, and then with all of them known.
struct collected {
    struct item {
        std::string text{};
        std::size_t bytes = 0;  // in the structure, for the few that are there
    };
    std::vector<item> values{};             // in the order of the document
    std::vector<std::uint8_t> structure{};  // of all blocks
};

/// The parts of a compressed stream, or of one that is only prepared for it.
class stream_reader {
public:
    stream_reader(std::span<const std::uint8_t> in, bool is_compressed) : in_(in), is_compressed_(is_compressed) {
        is_compressed_ ? next() : open(in_);
    }
    stream_reader(const stream_reader&) = delete;
    stream_reader& operator=(const stream_reader&) = delete;

    bit_reader& reader() { return reader_; }
    std::size_t position() const { return part_.size() - reader_.rest().size(); }
    std::span<const std::uint8_t> since(std::size_t start) const { return part_.subspan(start, position() - start); }

    /// The current part ends here. An empty one is not in the stream, so if nothing was read, what
    /// is there belongs to the next.
    void next() {
        if (!is_compressed_ || !reader_.ok() || (position() == 0 && !part_.empty())) return;
        if (reader_.remaining() > 0) return reader_.fail(errc::trailing_data);
        buffer_.clear();
        while (buffer_.empty() && !in_.empty()) {
            const auto size = inflate(in_, buffer_, max_size - total_);
            if (!size) throw document_error("the compressed data is damaged, or too large");
            in_ = in_.subspan(*size);
        }
        total_ += buffer_.size();
        open(buffer_);
    }
    bool at_end() const { return reader_.remaining() == 0 && (!is_compressed_ || in_.empty()); }

private:
    static constexpr std::size_t max_size = std::size_t{1} << 30;

    void open(std::span<const std::uint8_t> part) {
        part_ = part;
        reader_ = bit_reader(part);
        reader_.align_to_bytes();
    }

    std::span<const std::uint8_t> in_;  // what has not been decompressed
    bool is_compressed_;
    std::vector<std::uint8_t> buffer_{};
    std::size_t total_ = 0;
    std::span<const std::uint8_t> part_{};
    bit_reader reader_{part_};
};

class decoder {
public:
    /// `taken`: prefixes that must stay undeclared.
    decoder(xml_codec::state& codec, const exi_options& options, bit_reader& r, layout form, bool use_default,
            std::set<std::string>& taken, const collected* known = nullptr)
        : codec_(codec),
          options_(options),
          r_(r),
          representations_(options.representations, codec.schemas, !options.validate),
          names_(codec.names),
          strings_(new_strings()),
          types_(options),
          pretty_(form == layout::pretty),
          use_default_(use_default && !options.prefixes),
          taken_(taken),
          known_(known) {}

    /// Reads all blocks.
    static collected collect(xml_codec::state& codec, const exi_options& options, stream_reader& in, content what) {
        collected out;
        std::set<std::string> taken;
        decoder d(codec, options, in.reader(), layout::compact, false, taken);
        d.source_ = &in;
        d.collected_ = &out;
        d.run(what);
        d.end_block();
        if (!in.at_end()) d.fail(errc::trailing_data);
        return out;
    }

    /// Notes where self-contained elements are.
    bool needs_other_prefixes() const { return needs_other_prefixes_; }
    void list_in(std::vector<self_contained_element>* found) { found_ = found; }

    /// `contained`: a self-contained element, which is a fragment.
    std::string run(content what, bool contained = false) {
        const bool fragment = what == content::fragment;
        const bool new_line = pretty_;
        if (contained) {
            // What is outside of the element may have changed these, but nobody knows.
            keep_spaces_ = true;
            has_doctype_ = options_.dtd;
        }
        root_codes codes(codec_, what);
        auto others = outside(options_, !fragment);
        std::size_t roots = 0;
        for (;;) {
            const auto next = read_event(codes.count(), others, roots == 0 ? errc::unknown_root : errc::invalid_event_code);
            const bool is_last = !next.what && (fragment || roots > 0) && next.code + 1 == codes.count();
            if (is_last) break;
            if (new_line && !out_.empty()) out_ += '\n';
            if (next.what) {
                *next.what == other::doctype ? read_doctype_event() : note(next.is_instruction);
                continue;
            }
            if (contained && roots > 0) fail(errc::trailing_data);
            root(codes, next.code, contained);
            ++roots;
            if (!fragment) {
                codes.finish();
                others = outside(options_, false);
            }
        }
        if (contained && roots == 0) fail(errc::unknown_root);
        check();
        return std::move(out_);
    }

private:
    /// One that is being written.
    struct element {
        qname name;
        std::string inherited;  // the default namespace inside, unless the stream has the declarations
        bool is_contained = false;
        std::string tag{};
        // Until the declarations of the element have been read, its prefix is not certain.
        bool has_tag = false;
        std::size_t tag_at = 0;
        std::optional<std::string> prefix{};
        std::set<std::string> declared{};
    };

    void root(root_codes& codes, std::size_t code, bool contained) {
        auto known = codes.name(code);
        const particle* const p = known && codec_.informed ? &codec_.root(*known, codes.what()) : nullptr;
        if (!known) {
            if (code != codes.unknown() || (validates_ && !contained && code > 0)) fail(to_string(errc::unknown_root));
            known = read_name(nullptr);
            if (codes.code(*known)) fail(errc::invalid_content);
            codes.learn(*known);
        }
        const auto& name = *known;
        prefixes_.clear();
        used_prefixes_.clear();
        next_prefix_ = 1;

        // Without declarations in the stream, they are only known afterwards; they go right after
        // the first name.
        element e{.name = name, .inherited = use_default_ ? name.uri : "", .is_contained = contained};
        open(e);
        const auto declared_at = out_.size();
        const auto default_uri = e.inherited;
        p ? declared(*p, e) : any(e);
        close();
        check();

        std::string added;
        const auto declare = [&](std::string_view as, std::string_view uri) {
            added += std::format(" {}=\"", as);
            append_escaped(added, uri, true);
            added += '"';
        };
        if (!default_uri.empty()) declare("xmlns", default_uri);
        for (const auto& [uri, prefix] : prefixes_) declare("xmlns:" + prefix, uri);
        out_.insert(declared_at, added);
    }

    [[noreturn]] void fail(std::string_view why) const {
        std::string where;
        for (const auto& p : path_) where += std::format("/{}", p);
        throw document_error(std::format("{}{}{}", where, where.empty() ? "" : ": ", why));
    }
    void check() const {
        if (!r_.ok()) fail(std::format("{} at bit {}", to_string(r_.error().code), r_.error().bit));
    }
    [[noreturn]] void fail(errc code) {
        r_.fail(code);
        check();
        std::unreachable();
    }

    // --- values

    using value_type = std::shared_ptr<const schema::simple_type>;  // null for a string without type

    struct pending {
        value_type type;
        std::size_t number;  // in collected
    };

    /// Whether values are still to come, and only the structure counts.
    bool is_collecting() const { return collected_ != nullptr; }

    std::string read_now(const value_type& type, const qname& of) {
        strings_.use(of);
        try {
            auto out = type ? values::read(r_, *type, strings_, of == xsi_nil ? representations{} : representations_, !validates_)
                            : strings_.read(r_);
            check();
            return out;
        } catch (const values::invalid_value& e) {
            fail(std::format("a value is {}", e.what()));
        }
    }

    /// `of`: the element or attribute. `in_structure`: not grouped with other values, because it
    /// changes the grammar. The others are empty while collecting.
    std::string read_value(const value_type& type, const qname& of, bool in_structure = false) {
        if (known_) {
            const auto& [text, bytes] = known_->values[next_known_++];
            for (std::size_t i = 0; i < bytes; ++i) r_.bits(8);
            return text;
        }
        if (!is_collecting()) return read_now(type, of);
        auto& all = collected_->values;
        if (in_structure) {
            const auto start = source_->position();
            auto text = read_now(type, of);
            all.emplace_back(text, source_->position() - start);
            return text;
        }
        block_.add(of, {type, all.size()});
        all.emplace_back();
        if (block_.count() >= options_.block_size) end_block();
        return "";
    }

    void end_block() {
        const auto structure = source_->since(block_start_);
        collected_->structure.insert(collected_->structure.end(), structure.begin(), structure.end());
        const auto block = std::exchange(block_, {});
        if (block.is_split()) source_->next();
        for (const auto& stream : block.streams()) {
            for (const auto* const channel : stream) {
                for (const auto& v : channel->values) {
                    collected_->values[v.number].text = read_now(v.type, channel->name);
                }
            }
            source_->next();
        }
        check();
        block_start_ = source_->position();
    }

    // --- event codes

    struct any_event {
        std::size_t code = 0;         // of the first level
        std::optional<other> what{};  // unless the first level says it all
        bool is_instruction = false;  // for notes
    };

    /// `count`: how many codes the first level has, besides the one for all the others.
    any_event read_event(std::size_t count, const other_events& others, errc otherwise = errc::invalid_event_code) {
        any_event out;
        out.code = r_.bits(schema::code_width(count + (others.empty() ? 0 : 1)));
        check();
        if (out.code < count) return out;
        if (others.empty() || out.code > count) fail(otherwise);
        out.what = others.at(r_.bits(others.width()));
        check();
        if (!out.what) fail(errc::invalid_event_code);
        if (*out.what == other::note) {
            const bool both = options_.comments && options_.processing_instructions;
            out.is_instruction = both ? r_.bits(1) != 0 : options_.processing_instructions;
            check();
        }
        return out;
    }

    // --- names

    static void append_escaped(std::string& out, std::string_view text, bool in_attribute) {
        for (const char c : text) {
            switch (c) {
                case '&': out += "&amp;"; break;
                case '<': out += "&lt;"; break;
                case '>': out += "&gt;"; break;
                case '\r': out += "&#13;"; break;
                case '"': out += in_attribute ? "&quot;" : "\""; break;
                case '\t': out += in_attribute ? "&#9;" : "\t"; break;
                case '\n': out += in_attribute ? "&#10;" : "\n"; break;
                default: out += c;
            }
        }
    }

    /// Makes one up, if the stream does not have the prefixes.
    const std::string& prefix_of(const std::string& uri) {
        static const std::string xml = "xml";
        if (uri == name_table::xml) return xml;
        const auto [at, added] = prefixes_.try_emplace(uri);
        if (!added) return at->second;
        const auto usable = [&](std::string_view prefix) {
            return prefix != "xml" && !taken_.contains(std::string(prefix)) &&
                   !used_prefixes_.contains(std::string(prefix));
        };
        std::string prefix = uri == xsi && usable("xsi") ? "xsi" : "";
        for (const auto a : codec_.schemas.main().attributes()) {
            const std::string_view name = a.name();
            if (prefix.empty() && name.starts_with("xmlns:") && uri == a.value() && usable(name.substr(6))) {
                prefix = name.substr(6);
            }
        }
        while (prefix.empty()) {
            if (const auto candidate = std::format("ns{}", next_prefix_++); usable(candidate)) prefix = candidate;
        }
        used_prefixes_.insert(prefix);
        return at->second = prefix;
    }

    /// The document uses this prefix without declaring it, so it must not get a meaning.
    void leave_undeclared(std::string_view prefix) {
        if (is_collecting() || options_.prefixes || !taken_.emplace(prefix).second) return;
        // Goes on to the end nevertheless, so that the next attempt knows all of them.
        if (used_prefixes_.contains(std::string(prefix))) needs_other_prefixes_ = true;
    }

    std::string tag_of(const qname& name, const std::string& inherited) {
        return name.uri == inherited || name.uri.empty() ? name.local : prefix_of(name.uri) + ":" + name.local;
    }

    static std::string with_prefix(const std::string& prefix, const std::string& local) {
        return prefix.empty() ? local : prefix + ":" + local;
    }

    /// What a prefix from the stream stands for at this place. Null if it is not declared.
    const std::string* bound(std::string_view prefix) const {
        const auto known = meanings_.find(prefix);
        return known == meanings_.end() || known->second.empty() ? nullptr : &known->second.back();
    }
    void check_bound(const std::string& prefix, const std::string& uri) const {
        const auto* const known = bound(prefix);
        if (known == nullptr || *known != uri) {
            fail(std::format("the prefix '{}' does not stand for the namespace '{}'", prefix, uri));
        }
    }

    /// The name of an attribute, whose qname has just been read.
    std::string attribute_name(const qname& name) {
        if (!options_.prefixes) return name.uri.empty() ? name.local : prefix_of(name.uri) + ":" + name.local;
        const auto prefix = names_.read_prefix(r_, name.uri);
        check();
        if (!prefix || prefix->empty() != name.uri.empty()) fail(std::format("the attribute '{}' has no prefix", name.local));
        if (!name.uri.empty()) check_bound(*prefix, name.uri);
        return with_prefix(*prefix, name.local);
    }

    /// Of an element or attribute that a wildcard let through, or a type.
    qname read_name(const std::string* uri) {
        auto name = uri ? names_.read_local(r_, *uri) : names_.read(r_);
        check();
        check_name(name);
        return name;
    }
    void check_name(const qname& name) const {
        if (!is_xml_name(name.local) || !is_xml_text(name.uri) || name.uri == "http://www.w3.org/2000/xmlns/") {
            fail("a name contains a character that XML does not allow");
        }
    }

    // --- output

    /// Starts an element whose name has just been read.
    void open(element& e) {
        path_.push_back(e.name.local);
        if (path_.size() > max_depth) fail(std::format("more than {} levels of elements", max_depth));
        scopes_.push_back(bindings_.size());
        out_ += '<';
        e.tag_at = out_.size();
        if (options_.prefixes) {
            e.prefix = names_.read_prefix(r_, e.name.uri);
            check();
            return;
        }
        e.tag = tag_of(e.name, e.inherited);
        e.has_tag = true;
        out_ += e.tag;
    }
    void close() {
        path_.pop_back();
        for (; bindings_.size() > scopes_.back(); bindings_.pop_back()) meanings_.find(bindings_.back())->second.pop_back();
        scopes_.pop_back();
    }

    /// A namespace that the element declares.
    void declaration(element& e) {
        const auto [uri, prefix] = names_.read_declaration(r_);
        const bool is_own = r_.bits(1) != 0;
        check();
        const bool is_reserved = prefix == "xmlns" || uri == "http://www.w3.org/2000/xmlns/" ||
                                 (prefix == "xml") != (uri == name_table::xml);
        if (is_reserved || !is_xml_text(uri) || (uri.empty() && !prefix.empty()) || (!prefix.empty() && !is_xml_name(prefix)) ||
            (e.declared.contains(prefix) && *bound(prefix) != uri)) {
            fail(std::format("the prefix '{}' cannot stand for the namespace '{}'", shortened(prefix), shortened(uri)));
        }
        if (is_own) e.prefix = prefix;
        if (!e.declared.insert(prefix).second) return;  // for a second time
        bindings_.push_back(prefix);
        meanings_[prefix].push_back(uri);
        put_attribute(prefix.empty() ? "xmlns" : "xmlns:" + prefix, uri);
    }

    /// After the declarations.
    void finish_tag(element& e) {
        if (std::exchange(e.has_tag, true)) return;
        if (!e.prefix) fail(std::format("the namespace '{}' has no prefix", e.name.uri));
        check_bound(*e.prefix, e.name.uri);
        e.tag = with_prefix(*e.prefix, e.name.local);
        out_.insert(e.tag_at, e.tag);
    }

    struct attribute {
        qname name;
        std::string tag;
        std::string value;
    };
    using attribute_list = std::vector<attribute>;

    void put_attribute(std::string_view name, std::string_view value) {
        out_ += std::format(" {}=\"", name);
        append_escaped(out_, value, true);
        out_ += '"';
    }

    /// In a fixed order, because EXI has more than one way to write them.
    void put_attributes(attribute_list& all) {
        std::ranges::sort(all, {}, &attribute::name);
        for (std::size_t i = 0; i < all.size(); ++i) {
            if (i > 0 && all[i - 1].name == all[i].name) fail(std::format("two attributes '{}'", all[i].name.local));
            put_attribute(all[i].tag, all[i].value);
            if (all[i].name == xml_space) keep_spaces_ = all[i].value == "preserve";
        }
    }

    /// The attribute xsi:type. Returns the name of the type.
    qname type_attribute(const element& e) {
        const auto tag = attribute_name(xsi_type);
        if (options_.lexical_values) {
            const auto text = read_value(nullptr, xsi_type, true);
            const auto word = trimmed(text);
            const auto colon = word.find(':');
            const auto* const uri = colon == 0 ? nullptr : bound(colon == word.npos ? "" : word.substr(0, colon));
            const std::string local(uri == nullptr || colon == word.npos ? word : word.substr(colon + 1));
            const bool is_wrong = validates_ ? uri == nullptr || !is_xml_name(local) : local.empty() || !is_xml_text(text);
            if (!options_.prefixes || is_wrong) fail("xsi:type is not a name with a known prefix");
            put_attribute(tag, text);
            return {uri ? *uri : "", local};
        }
        auto name = names_.read(r_);
        check();
        if (validates_) {
            check_name(name);
        } else if (name.local.empty() || trimmed(name.local) != name.local || !is_xml_text(name.local) || !is_xml_text(name.uri)) {
            fail("xsi:type is not a name");
        }
        const auto colon = name.local.find(':');
        if (name.uri.empty() && colon != name.local.npos) {
            const auto prefix = std::string_view(name.local).substr(0, colon);
            if (options_.prefixes) names_.read_prefix(r_, name.uri);
            check();
            if (!prefix.empty()) {
                if (bound(prefix) != nullptr) fail(std::format("the prefix '{}' stands for a namespace", prefix));
                leave_undeclared(prefix);
            }
            put_attribute(tag, name.local);
            return name;
        }
        if (options_.prefixes) {
            const auto prefix = names_.read_prefix(r_, name.uri);
            check();
            if (!prefix) fail(std::format("the namespace '{}' has no prefix", name.uri));
            check_bound(*prefix, name.uri);
            if (prefix->empty() && colon != name.local.npos) fail("xsi:type is not a name");
            put_attribute(tag, with_prefix(*prefix, name.local));
        } else {
            if (name.uri.empty() && !e.inherited.empty()) throw default_namespace_in_the_way{};
            put_attribute(tag, colon == name.local.npos ? tag_of(name, e.inherited) : prefix_of(name.uri) + ":" + name.local);
        }
        return name;
    }

    std::string literal() {
        auto out = names::read_literal(r_);
        check();
        return out;
    }

    void note(bool is_an_instruction) {
        if (is_an_instruction) {
            const auto target = literal(), text = literal();
            if (!is_instruction(target, text)) fail("a processing instruction that XML does not allow");
            out_ += std::format("<?{}{}{}?>", target, text.empty() ? "" : " ", text);
        } else {
            const auto text = literal();
            if (!is_comment(text)) fail("a comment that XML does not allow");
            out_ += std::format("<!--{}-->", text);
        }
    }

    void read_doctype_event() {
        doctype type;
        for (auto* part : {&type.name, &type.public_id, &type.system_id, &type.text}) *part = literal();
        // It must be possible to tell where it ends.
        const auto xml = type.to_xml();
        pugi::xml_document document;
        const auto text = xml + "<a/>";
        const auto result = document.load_buffer(text.data(), text.size(), pugi::parse_doctype, pugi::encoding_utf8);
        const auto first = document.first_child();
        if (has_doctype_ || !result || xml.contains('\r') || first.type() != pugi::node_doctype ||
            first.next_sibling().name() != std::string_view("a") || first.next_sibling().next_sibling() ||
            read_doctype(first.value()) != type) {
            fail("a DTD that XML does not allow");
        }
        has_doctype_ = true;
        out_ += xml;
    }

    std::string entity() {
        const auto name = literal();
        if (!has_doctype_ || !is_xml_name(name) || is_known_entity(name)) fail("a reference to an entity that cannot exist");
        return std::format("&{};", name);
    }

    /// Whether the encoder would write a text as a value of the type.
    bool fits(const particle& p, std::string_view text) {
        return options_.lexical_values || values::can_write(*types_.of(p), text, representations_);
    }

    /// What becomes of a text that was written as a string, although it could have been a value of the type.
    std::string canonical(const particle& p, const std::string& text) try {
        if (options_.lexical_values || !fits(p, text)) return text;
        std::vector<std::uint8_t> buffer(text.size() * 8 + 1024);
        bit_writer w(buffer);
        strings table(exi_options::unlimited, 0, false);
        const auto type = types_.of(p);
        values::write(w, *type, text, table, representations_);
        if (!w.ok()) fail(to_string(w.error().code));
        bit_reader r(buffer);
        return values::read(r, *type, table, representations_);
    } catch (const values::invalid_value& e) {
        fail(std::format("a value is {}", e.what()));
    }

    /// Collects the content of one element. White space next to elements, comments and processing
    /// instructions means nothing, and the encoder would drop it.
    struct content_writer {
        decoder& d;
        element& e;
        bool indent;
        bool keep_blank;
        std::string text{};
        bool open = true;  // the start tag
        bool has_markup = false;
        bool after_markup = false;
        bool drop_blank = false;  // text that is only white space

        /// Text in an element with a value. Which part is the value only turns out at the end.
        struct part {
            std::size_t begin;
            std::size_t end;
            std::string text;
            bool is_first;  // of all the content
        };
        std::vector<part> parts{};

        void add_part(const std::string& more, bool is_first) {
            if (more.empty()) return;
            close_tag();
            const auto begin = d.out_.size();
            append_escaped(d.out_, more, false);
            if (parts.empty() || parts.back().end != begin) {
                parts.push_back({begin, 0, more, is_first});
            } else {
                parts.back().text += more;
            }
            parts.back().end = d.out_.size();
        }

        void close_tag() {
            if (std::exchange(open, false)) d.out_ += '>';
        }
        void flush(bool before_markup) {
            if (drop_blank && is_blank(text)) text.clear();
            if (!text.empty() && (keep_blank || !(before_markup || after_markup) || !is_blank(text))) {
                close_tag();
                append_escaped(d.out_, text, false);
            }
            text.clear();
        }
        void new_line(std::size_t depth) const {
            if (indent) d.out_ += '\n' + std::string(depth * 2, ' ');
        }
        void before_markup() {
            flush(true);
            close_tag();
            has_markup = after_markup = true;
            new_line(d.path_.size());
        }
        /// Calls `inside` for what follows "<name".
        void child(const qname& name, auto inside) {
            before_markup();
            const bool undeclare = name.uri.empty() && !e.inherited.empty();
            element next{.name = name, .inherited = undeclare ? "" : e.inherited};
            d.open(next);
            if (undeclare) d.out_ += " xmlns=\"\"";
            inside(next);
            d.close();
        }
        void note(bool is_instruction) {
            before_markup();
            d.note(is_instruction);
        }
        void entity() {
            const auto reference = d.entity();
            drop_blank = false;  // white space next to it may be part of a text
            flush(false);
            close_tag();
            after_markup = false;
            d.out_ += reference;
        }
        void end() {
            flush(false);
            if (has_markup) new_line(d.path_.size() - 1);
            d.out_ += open ? "/>" : std::format("</{}>", e.tag);
        }
    };

    std::string value(const particle& p, const qname& of, bool in_structure = false) {
        const auto& type = *p.type.simple;
        if (values::needs_prefixes(type) && !options_.prefixes && validates_) {
            fail("xs:QName and xs:NOTATION need the prefixes of the document, which the options must keep");
        }
        auto out = read_value(types_.of(p), of, in_structure);
        if (is_collecting() && !in_structure) return out;
        if (values::needs_prefixes(type)) {
            for (auto rest = std::string_view(out); type.qualified || type.base == schema::kind::list;) {
                const auto word = next_word(rest);
                if (word.empty()) break;
                const auto colon = word.find(':');
                if (colon == word.npos || bound(word.substr(0, colon))) continue;
                leave_undeclared(word.substr(0, colon));
                if (validates_) fail(std::format("the prefix of '{}' is not declared", shortened(word)));
            }
        }
        if (validates_ && !has_fixed_value(p, out)) fail(std::format("must have the fixed value '{}'", *p.default_value));
        return out;
    }

    std::string string(const qname& of) {
        auto out = read_value(nullptr, of);
        if (!is_xml_text(out)) fail("a string contains a character that XML does not allow");
        return out;
    }

    // --- elements that can be read on their own

    strings new_strings() const {
        return {options_.value_max_length, options_.value_partition_capacity, options_.lexical_values};
    }

    /// A fragment inside of the stream, which knows nothing about the rest (EXI 8.4.3 and 8.5.4.4.1).
    /// `p` is how the schema declares it here, if it does.
    void contained(element& e, const particle* p) {
        if (e.is_contained || !e.declared.empty()) fail(errc::invalid_content);
        e.is_contained = true;
        const auto& roots = codec_.roots(content::fragment);
        const auto known = roots.codes.find(e.name);
        const bool is_known = known != roots.codes.end();
        const auto count = roots.codes.size() + 2;
        const auto others = outside(options_, false);

        auto names_outside = std::exchange(names_, names(codec_.names));
        auto strings_outside = std::exchange(strings_, strings_.fresh());
        auto learned_outside = std::exchange(learned_, {});
        r_.skip_to_byte();
        const auto begin = r_.rest().size();
        const auto number = found_ ? found_->size() : 0;
        if (found_) found_->push_back({{e.name.uri, e.name.local}, begin, 0});
        const auto code = read_event(count, others);
        if (code.what || code.code != (is_known ? known->second : roots.codes.size()) ||
            (!is_known && read_name(nullptr) != e.name)) {
            fail("a self-contained element does not have the name of the element that it is in");
        }
        if (options_.prefixes) {
            if (auto prefix = names_.read_prefix(r_, e.name.uri)) e.prefix = std::move(prefix);
            check();
        }
        if (is_known) {
            declared(codec_.contained(e.name, p), e);
        } else {
            any(e);
        }
        const auto last = count + (is_known || codec_.informed ? 0 : 1);  // the grammar has learned the element
        const auto end = read_event(last, others);
        if (end.what || end.code + 1 != last) fail(errc::trailing_data);
        r_.skip_to_byte();
        if (found_) (*found_)[number].size = begin - r_.rest().size();
        names_ = std::move(names_outside);
        strings_outside.continue_after(strings_);
        strings_ = std::move(strings_outside);
        learned_ = std::move(learned_outside);
    }

    // --- elements that the schema declares. All of these write what follows "<name".

    void declared(const particle& p, element& e) {
        if (!p.type) fail(reason(p));
        if (validates_ && is_relaxed(p.type)) fail(not_validated);
        if (p.abstract && validates_) fail(std::format("{}: is abstract", p.name.local));
        typed(p, p.type, e, false);
    }

    /// `has_type`: xsi:type has already been there.
    void typed(const particle& p, type_ref type, element& e, bool has_type) {
        const auto check_supported = [&] {
            if (type.complex && !type.complex->why.empty()) fail(type.complex->why);
        };
        check_supported();
        auto may = has_type ? exits{} : exits_of(codec_, options_, type, p);
        bool may_declare = !has_type, has_nil = false, nil = false;
        any_event next;
        // Look for the events that come before the attributes, and change the grammar.
        for (;;) {
            auto& g = codec_.grammar_of(type, nil);
            next = read_event(g.at(0).productions.size(), undeclared(options_, g, 0, false, may));
            if (next.what == other::self_contained && may_declare) return contained(e, &p);
            if (next.what == other::declaration && may_declare) {
                declaration(e);
                continue;
            }
            may_declare = false;
            finish_tag(e);
            if (next.what == other::type && !has_type && !has_nil) {
                has_type = true;
                const auto name = type_attribute(e);
                auto target = codec_.schemas.find_type(name);
                if (!target && validates_) fail(std::format("xsi:type names the unknown type '{}'", name.local));
                if (validates_ && !is_derived(target, type)) {
                    fail(std::format("the type '{}' is not derived from that of the schema", name.local));
                }
                if (target) {
                    type = std::move(target);
                    check_supported();
                    may = {};
                }
                continue;
            }
            if (next.what == other::nil && !has_nil && (p.nillable || !validates_)) {
                has_nil = true;
                auto tag = options_.prefixes ? attribute_name(xsi_nil) : "";
                static const auto boolean = schema::schema_set().find_type({std::string(schema::xs), "boolean"});
                const auto text = value({.type = boolean}, xsi_nil, true);
                nil = trimmed(text) == "true" || trimmed(text) == "1";
                if (nil || options_.lexical_values) {
                    if (!options_.prefixes) tag = attribute_name(xsi_nil);  // only now: this declares the prefix
                    put_attribute(tag, text);
                }
                if (nil) may = {};
                continue;
            }
            break;
        }
        if (type.complex && type.complex->abstract && validates_) fail(errc::invalid_content);
        auto as = p;
        as.type = type;
        structure(as, codec_.grammar_of(type, nil), may, next, e, nil, has_nil);
    }

    /// An attribute that is not declared at this place, or does not have a value of its type.
    void deviating_attribute(bool is_typed, automaton& g, std::size_t& at, attribute_list& found, bool has_nil) {
        const auto& s = g.at(at);
        const auto count = untyped_attributes(s);
        const std::size_t which = is_typed ? count - 1 : r_.bits(schema::code_width(count));
        check();
        if (which >= count) fail(errc::invalid_event_code);
        const bool is_declared = which + 1 < count;
        const auto name = is_declared ? s.productions[which].of->name : read_name(nullptr);
        if (is_declared) at = g.follow(at, which);
        if (name == xsi_type || (name == xsi_nil && (is_typed || has_nil)) || name == qname{"", "xmlns"}) {
            fail(errc::invalid_content);
        }
        const bool is_dropped = is_schema_location(name);
        auto tag = is_dropped && !options_.prefixes ? "" : attribute_name(name);
        const auto known = is_typed && name.uri != xsi ? codec_.schemas.find_attribute(name) : std::nullopt;
        auto text = known ? value(*known, name) : string(name);
        if (name == xsi_nil && !is_collecting() && is_boolean(text)) fail(errc::invalid_content);
        if (!is_dropped) found.emplace_back(name, std::move(tag), std::move(text));
    }

    /// There is more than one way to write what the schema does not allow. Makes values look like
    /// those of the encoder, and returns the state that it is in after the attributes.
    std::size_t as_encoded(automaton& g, attribute_list& found) {
        std::ranges::sort(found, {}, &attribute::name);
        std::size_t at = 0;
        for (auto& a : found) {
            const auto code = a.name == xsi_nil ? std::nullopt : find(g.at(at), g.type(), a.name, true, validates_);
            const bool is_declared = code && g.at(at).productions[*code].what == event::attribute;
            const auto global = is_declared || a.name.uri == xsi ? std::nullopt : codec_.schemas.find_attribute(a.name);
            const auto* const of = is_declared ? g.at(at).productions[*code].of : global ? &*global : nullptr;
            if (of && !is_collecting()) a.value = canonical(*of, a.value);
            if (is_declared) at = g.follow(at, *code);
        }
        return at;
    }

    /// The same for the text of an element with a value: the first one that can be is the value.
    void as_encoded(const particle& p, std::vector<content_writer::part>& parts, bool has_entity, bool starts_with_value) {
        const bool has_text = std::ranges::any_of(parts, [](const auto& part) { return !is_blank(part.text); });
        bool has_value = false;
        std::vector<std::string> texts;
        for (const auto& part : parts) {
            auto& text = texts.emplace_back();
            if (has_text && !has_entity && is_blank(part.text)) continue;
            text = part.text;
            if (has_value || (part.is_first && !starts_with_value) || !fits(p, text)) continue;
            has_value = true;
            text = canonical(p, text);
        }
        if (parts.empty()) return;
        std::string rest;  // in one go: there can be very many
        for (std::size_t i = 0; i < parts.size(); ++i) {
            append_escaped(rest, texts[i], false);
            const auto next = i + 1 < parts.size() ? parts[i + 1].begin : out_.size();
            rest.append(out_, parts[i].end, next - parts[i].end);
        }
        out_.replace(parts.front().begin, out_.npos, rest);
    }

    /// `next`: the first event, which has already been read. `nil`: xsi:nil="true".
    void structure(const particle& of_element, automaton& g, exits may, any_event next, element& e, bool nil, bool has_nil) {
        const bool pretty_outside = pretty_;
        const bool mixed = g.type().mixed, has_value = g.has_value();
        pretty_ = pretty_ && !mixed && !has_value;
        const bool spaces_outside = keep_spaces_;
        content_writer out{*this, e, pretty_, has_value};
        attribute_list found;
        bool in_attributes = true, started = false;
        std::vector<std::size_t> items;
        std::size_t at = 0;
        // Only if there is something that the schema does not allow.
        bool has_odd_attribute = false, has_odd_text = false, has_entity = false;
        std::size_t encoder_at = 0;  // the state after the attributes, if the encoder had written them
        out.drop_blank = nil || (!mixed && !has_value);
        const auto type_of = [&](const production& p) -> const particle& { return p.of->type ? *p.of : of_element; };
        const auto is_empty_allowed = [&](const particle& p) { return !validates_ || accepts_empty(p, *types_.of(p)); };
        const auto end_attributes = [&] {
            if (!std::exchange(in_attributes, false)) return;
            encoder_at = has_odd_attribute ? as_encoded(g, found) : at;
            put_attributes(found);
            out.keep_blank = has_value || (mixed && (options_.lexical_values || keep_spaces_));
        };
        for (;; next = read_event(g.at(at).productions.size(), undeclared(options_, g, at, started, may))) {
            const auto& s = g.at(at);
            if (next.what) {
                if (may_deviate_) {
                    const auto what = *next.what;
                    if (what == other::attribute || what == other::untyped_attribute) {
                        has_odd_attribute = true;
                        deviating_attribute(what == other::attribute, g, at, found, has_nil);
                        continue;
                    }
                    end_attributes();
                    if (what == other::end) break;
                    const bool is_first = !std::exchange(started, true);
                    if (is_first) at = g.content_start();
                    if (what == other::note) {
                        out.note(next.is_instruction);
                    } else if (what == other::entity) {
                        out.indent = out.indent && mixed;
                        out.entity();
                        has_entity = true;
                    } else if (what == other::text) {
                        const auto text = string(e.name);
                        has_odd_text = true;
                        out.indent = false;
                        has_value ? out.add_part(text, is_first) : static_cast<void>(out.text += text);
                    } else if (what == other::element) {
                        const auto name = read_name(nullptr);
                        if (find(is_first ? g.at(encoder_at) : s, g.type(), name, false, validates_)) fail(errc::invalid_content);
                        out.child(name, [&](element& child) { any(child); });
                    } else {
                        fail(errc::invalid_content);
                    }
                    continue;
                }
                if (next.what == other::end) {
                    const auto code = code_of(s, event::value);
                    if (!code || !is_empty_allowed(type_of(s.productions[*code]))) fail(errc::undeclared_content);
                    end_attributes();
                    break;
                }
                if (next.what != other::note && !(next.what == other::entity && mixed)) fail(errc::undeclared_content);
                if (!s.in_content) fail(errc::invalid_content);
                end_attributes();
                next.what == other::note ? out.note(next.is_instruction) : out.entity();
                if (!std::exchange(started, true)) at = g.content_start();
                continue;
            }
            const auto& p = s.productions[next.code];
            at = g.follow(at, next.code);
            if (p.what == event::attribute) {
                auto tag = attribute_name(p.of->name);
                found.emplace_back(p.of->name, std::move(tag), value(*p.of, p.of->name));
                continue;
            }
            if (p.what == event::any_attribute) {
                const auto name = read_name(p.uri);
                const bool is_declared = std::ranges::contains(g.type().attributes, name, &particle::name);
                // The encoder comes here with one that is declared if a required one before it is missing.
                const bool is_wrong = find(s, g.type(), name, true, validates_) != next.code || (is_declared && !may_deviate_);
                has_odd_attribute = has_odd_attribute || is_declared;
                const bool is_special = validates_ ? name.uri == xsi : name == xsi_type || name == xsi_nil;
                if (is_wrong || is_special || name == qname{"", "xmlns"}) {
                    fail(errc::invalid_content);
                }
                const bool is_dropped = is_schema_location(name);
                auto tag = is_dropped && !options_.prefixes ? "" : attribute_name(name);
                const auto known = name.uri == xsi ? std::nullopt : codec_.schemas.find_attribute(name);
                auto text = known ? value(*known, name) : string(name);
                if (!is_dropped) found.emplace_back(name, std::move(tag), std::move(text));
                continue;
            }
            end_attributes();
            switch (p.what) {
                case event::value: {
                    const auto& of = type_of(p);
                    if (may_deviate_) {
                        const bool is_first = !std::exchange(started, true);
                        out.add_part(value(of, e.name), is_first);
                        break;
                    }
                    out.text = value(of, e.name);
                    if (out.text.empty() && !is_collecting() && !is_empty_allowed(of)) fail(errc::undeclared_content);
                    out.flush(false);
                    started = true;
                    break;
                }
                case event::text:
                    out.text += string(e.name);
                    started = true;
                    break;
                case event::element:
                    items.push_back(p.item);
                    started = true;
                    out.child(p.of->name, [&](element& child) { declared(codec_.element_of(p, g.type()), child); });
                    break;
                case event::any_element: {
                    const auto name = read_name(p.uri);
                    if (find(s, g.type(), name, false, validates_) != next.code) {
                        fail(errc::invalid_content);
                    }
                    items.push_back(p.item);
                    started = true;
                    out.child(name, [&](element& child) { any(child); });
                    break;
                }
                default: break;
            }
            if (p.what == event::end) break;
        }
        if (const auto wrong = !validates_ ? "" : check_all(g, items); !wrong.empty()) fail(wrong);
        if (has_value && has_odd_text) {
            const auto& s = g.at(g.content_start());
            const auto& p = type_of(s.productions[code_of(s, event::value).value()]);
            as_encoded(p, out.parts, has_entity, g.at(encoder_at).in_content);
        }
        out.end();
        pretty_ = pretty_outside;
        keep_spaces_ = spaces_outside;
    }

    // --- elements that a wildcard lets through, or that have no schema

    void any(element& e) {
        if (const auto* p = codec_.global(e.name)) return declared(*p, e);
        auto& g = learned_[e.name];
        // Without a schema, nobody knows which white space matters. But then it was dropped anyway
        // if there are only elements.
        const bool pretty_outside = std::exchange(pretty_, false);
        const bool spaces_outside = keep_spaces_;
        content_writer out{*this, e, false, false};
        attribute_list found;
        bool has_type = false, has_nil = false, started = false, may_declare = true;
        const auto start = [&] {
            if (std::exchange(started, true)) return;
            put_attributes(found);
            out.keep_blank = options_.lexical_values || keep_spaces_;
        };
        for (;;) {
            auto& s = started ? g.content : g.start;
            const auto next = read_event(s.size(), built_in::events(options_, started));
            if (next.what == other::self_contained) {
                if (!may_declare) fail(errc::invalid_content);
                pretty_ = pretty_outside;
                return contained(e, nullptr);
            }
            if (next.what == other::declaration) {
                if (!may_declare) fail(errc::invalid_content);
                declaration(e);
                continue;
            }
            if (std::exchange(may_declare, false)) finish_tag(e);
            if (next.what == other::note || next.what == other::entity) {
                start();
                next.what == other::note ? out.note(next.is_instruction) : out.entity();
                continue;
            }
            built_in::entry known{event::end};
            if (next.what) {
                switch (*next.what) {
                    case other::end: break;
                    case other::attribute: known.what = event::attribute; break;
                    case other::element: known.what = event::element; break;
                    case other::text: known.what = event::text; break;
                    default: fail(errc::invalid_event_code);
                }
                if (known.what == event::attribute || known.what == event::element) known.name = read_name(nullptr);
                if (!s.code(known)) s.add(known);
            } else {
                known = s.at(next.code);
            }
            if (known.what == event::attribute) {
                if (known.name == xsi_type) {
                    if (!found.empty() || has_nil || std::exchange(has_type, true)) fail(errc::invalid_content);
                    const auto name = type_attribute(e);
                    const auto type = codec_.informed ? codec_.schemas.find_type(name) : type_ref{};
                    if (!type) continue;
                    pretty_ = pretty_outside;
                    return typed({.name = e.name, .type = type, .nillable = !options_.strict}, type, e, true);
                }
                if ((known.name.uri == xsi && known.name != xsi_nil && validates_) || known.name == qname{"", "xmlns"}) {
                    fail(errc::invalid_content);
                }
                const bool is_dropped = is_schema_location(known.name);
                auto tag = is_dropped && !options_.prefixes ? "" : attribute_name(known.name);
                auto content = string(known.name);
                if (is_dropped) continue;
                if (known.name == xsi_nil && !validates_) {
                    has_nil = true;
                    if (!options_.lexical_values && is_boolean(content)) {
                        content = trimmed(content) == "true" || trimmed(content) == "1" ? "true" : "false";
                    }
                } else if (known.name == xsi_nil) {
                    const auto word = trimmed(content);
                    const bool is_valid = is_collecting() || word == "true" || word == "false" ||
                                          (options_.lexical_values && (word == "1" || word == "0"));
                    if (!is_valid || !found.empty() || std::exchange(has_nil, true)) fail(errc::invalid_content);
                    put_attribute(tag, options_.lexical_values ? content : std::string(word));
                    continue;
                }
                found.emplace_back(known.name, std::move(tag), std::move(content));
                continue;
            }
            start();
            if (known.what == event::end) break;
            if (known.what == event::text) {
                out.text += string(e.name);
            } else {
                out.child(known.name, [&](element& child) { any(child); });
            }
        }
        out.end();
        pretty_ = pretty_outside;
        keep_spaces_ = spaces_outside;
    }

    xml_codec::state& codec_;
    const exi_options& options_;
    const bool validates_ = options_.validate;
    const bool may_deviate_ = allows_deviations(options_);  // from the schema
    bit_reader& r_;
    representations representations_;
    names names_;
    strings strings_;
    value_types types_;
    std::map<qname, built_in> learned_{};
    bool pretty_;
    bool use_default_;
    std::set<std::string>& taken_;
    bool has_doctype_ = false;
    bool keep_spaces_ = false;  // because of xml:space
    std::string out_{};
    std::map<std::string, std::string> prefixes_{};  // that were made up, by namespace
    std::set<std::string> used_prefixes_{};
    std::size_t next_prefix_ = 1;
    bool needs_other_prefixes_ = false;
    // Those from the stream: what each prefix stands for, the innermost last, and the order they came in.
    std::map<std::string, std::vector<std::string>, std::less<>> meanings_{{"", {""}}, {"xml", {name_table::xml}}};
    std::vector<std::string> bindings_{};
    std::vector<std::size_t> scopes_{};  // how many bindings there were before each open element
    std::vector<std::string> path_{};

    std::vector<self_contained_element>* found_ = nullptr;

    // For compressed EXI only.
    const collected* known_;
    std::size_t next_known_ = 0;
    collected* collected_ = nullptr;
    stream_reader* source_ = nullptr;
    value_channels<pending> block_{};
    std::size_t block_start_ = 0;  // in the current part
};

}  // namespace

/// `read`: with a decoder. Again, if the prefixes that it made up do not work out.
static std::string with_decoder(xml_codec::state& codec, const exi_options& options, layout form, bit_reader& r,
                                const collected* known, auto read) {
    const auto start = r;
    std::set<std::string> taken;
    for (bool use_default = true;; r = start) {
        try {
            decoder d(codec, options, r, form, use_default, taken, known);
            auto out = read(d);
            if (!d.needs_other_prefixes()) return out;
        } catch (const default_namespace_in_the_way&) {
            use_default = false;
        }
    }
}

std::string decode_body(xml_codec::state& codec, const exi_options& options, content what, layout form, bit_reader& r,
                        std::vector<self_contained_element>* found) {
    const auto read = [&](decoder& d) {
        if (found) found->clear();
        d.list_in(found);
        return d.run(what);
    };
    if (!has_channels(options)) return with_decoder(codec, options, form, r, nullptr, read);
    stream_reader in(r.rest(), options.compression);
    const auto known = decoder::collect(codec, options, in, what);
    bit_reader structure(known.structure);
    structure.align_to_bytes();
    r = bit_reader({});  // everything has been read
    return with_decoder(codec, options, form, structure, &known, read);
}

std::string decode_self_contained(xml_codec::state& codec, const exi_options& options, layout form, bit_reader& r) {
    return with_decoder(codec, options, form, r, nullptr, [](decoder& d) { return d.run(content::fragment, true); });
}

}  // namespace mexido
