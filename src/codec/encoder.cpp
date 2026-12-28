// XML to EXI.

#include <charconv>
#include <format>

#include "codec/codec_state.hpp"
#include "compression/channels.hpp"

namespace mexido {
namespace {

/// Resolves character references. Null if malformed.
/// `entity` gets the name of any other entity, and returns whether that is all right.
std::optional<std::string> unescaped(std::string_view text, auto entity) {
    if (!is_xml_text(text)) return std::nullopt;
    std::string out;
    for (;;) {
        const auto start = text.find('&');
        out += text.substr(0, start);
        if (start == text.npos) return out;
        const auto end = text.find(';', start);
        if (end == text.npos) return std::nullopt;
        auto name = text.substr(start + 1, end - start - 1);
        text.remove_prefix(end + 1);
        constexpr std::pair<std::string_view, char> known[]{
            {"lt", '<'}, {"gt", '>'}, {"amp", '&'}, {"quot", '"'}, {"apos", '\''}};
        if (const auto* k = std::ranges::find(known, name, &std::pair<std::string_view, char>::first);
            k != std::end(known)) {
            out += k->second;
            continue;
        }
        if (!name.starts_with('#')) {
            if (!entity(name, out)) return std::nullopt;
            continue;
        }
        const bool hex = name.starts_with("#x");
        name.remove_prefix(hex ? 2 : 1);
        std::uint32_t c = 0;
        const auto [stop, error] = std::from_chars(name.data(), name.data() + name.size(), c, hex ? 16 : 10);
        if (error != std::errc{} || stop != name.data() + name.size() || !is_xml_character(c)) return std::nullopt;
        append_utf8(out, c);
    }
}

/// pugixml leaves the line ends of comments and the like as they are.
std::string with_line_feeds(std::string_view text) {
    std::string out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] != '\r') out += text[i];
        if (text[i] == '\r' && !text.substr(i + 1).starts_with('\n')) out += '\n';
    }
    return out;
}

std::string prefix_of(std::string_view name) {
    const auto colon = name.find(':');
    return std::string(colon == name.npos ? std::string_view{} : name.substr(0, colon));
}

class encoder {
public:
    encoder(xml_codec::state& codec, const exi_options& options, std::string_view source, bit_writer& w,
            std::vector<std::size_t>& stream_ends)
        : codec_(codec),
          options_(options),
          source_(source),
          w_(w),
          stream_ends_(stream_ends),
          representations_(options.representations, codec.schemas),
          names_(codec.names),
          strings_(new_strings()),
          types_(options) {}

    void run(const pugi::xml_document& document, content what) {
        const auto root = document.document_element();
        const auto& roots = codec_.roots(what);
        const bool fragment = what == content::fragment;
        // The codes are SE of each known element, SE(*), and in a fragment ED.
        auto count = roots.codes.size() + (fragment ? 2 : 1);
        auto others = outside(options_, !fragment);
        auto node = document.first_child();
        for (; node != root; node = node.next_sibling()) {
            if (node.type() == pugi::node_doctype) {
                doctype_event(node, count, others);
            } else {
                note(node, count, others);
            }
        }

        const auto name = name_of(root);
        if (const auto code = roots.codes.find(name); code != roots.codes.end()) {
            event_code(code->second, count, others);
            if (options_.prefixes) names_.write_prefix(w_, name.uri, prefix_of(root.name()));
            declared(root, codec_.root(name, what));
        } else {
            if (!roots.codes.empty() && !may_deviate_) {
                fail(root, std::format("the schema has no {} '{}' in the namespace '{}'",
                                       fragment ? "element" : "global element", name.local, name.uri));
            }
            event_code(roots.codes.size(), count, others);
            names_.write(w_, name);
            if (options_.prefixes) names_.write_prefix(w_, name.uri, prefix_of(root.name()));
            any(root, name);
            if (fragment && !codec_.informed) ++count;  // the grammar has learned the element
        }
        if (!fragment) {
            count = 1;
            others = outside(options_, false);
        }
        for (node = node.next_sibling(); node; node = node.next_sibling()) note(node, count, others);
        event_code(count - 1, count, others);
        if (has_channels(options_)) end_block();
        if (!w_.ok() && w_.error().code != errc::output_full) fail(root, to_string(w_.error().code));
    }

private:
    struct attribute {
        qname name;
        std::string prefix;
        std::string value;
    };
    struct attribute_list {
        std::vector<pugi::xml_attribute> declarations{};  // of namespaces
        std::optional<attribute> type{};                  // xsi:type
        std::optional<attribute> nil{};                   // xsi:nil
        std::vector<attribute> others{};                  // in the order of EXI
    };

    /// A part of the content of an element.
    struct piece {
        enum class kind : std::uint8_t { text, entity, element, note } what;
        std::string text{};  // or the name of the entity
        pugi::xml_node node{};
        bool is_markup() const { return what == kind::element || what == kind::note; }
    };

    [[noreturn]] void fail(pugi::xml_node node, std::string_view why) const {
        const auto at = static_cast<std::size_t>(std::max<std::ptrdiff_t>(node.offset_debug(), 0));
        const auto line = 1 + std::ranges::count(source_.substr(0, at), '\n');
        throw document_error(std::format("line {}, in {}: {}", line, node.name(), why));
    }

    // --- values

    struct pending {
        pugi::xml_node node;
        std::shared_ptr<const schema::simple_type> type;  // null for a string without type
        std::string text;
    };

    /// `of`: the element or attribute.
    void put_now(const qname& of, const pending& v) {
        strings_.use(of);
        if (!v.type) return strings_.write(w_, v.text);
        try {
            values::write(w_, *v.type, v.text, strings_, of == xsi_nil ? representations{} : representations_,
                          may_deviate_);
        } catch (const values::invalid_value& e) {
            const std::string_view why = e.what();
            fail(v.node, why.contains('\'') ? std::string(why) : std::format("'{}' is {}", shortened(v.text), why));
        }
    }
    void put(const qname& of, pending v) {
        if (!has_channels(options_)) return put_now(of, v);
        block_.add(of, std::move(v));
        if (block_.count() >= options_.block_size) end_block();
    }

    void end_block() {
        const auto block = std::exchange(block_, {});
        const auto end_stream = [&] { stream_ends_.push_back(w_.bytes_written()); };
        if (block.is_split()) end_stream();
        for (const auto& stream : block.streams()) {
            for (const auto* const channel : stream) {
                for (const auto& v : channel->values) {
                    if (!w_.ok()) return;
                    put_now(channel->name, v);
                }
            }
            end_stream();
        }
    }

    // --- event codes

    /// `count`: how many codes the first level has, besides the one for all the others.
    void event_code(std::size_t code, std::size_t count, const other_events& others) {
        w_.bits(static_cast<std::uint32_t>(code), schema::code_width(count + (others.empty() ? 0 : 1)));
    }
    bool event_code(other what, std::size_t count, const other_events& others) {
        const auto code = others.code(what);
        if (!code) return false;
        event_code(count, count, others);
        w_.bits(*code, others.width());
        return true;
    }

    /// A comment or processing instruction that the options keep.
    void note(pugi::xml_node node, std::size_t count, const other_events& others) {
        const bool is_instruction_node = node.type() == pugi::node_pi;
        if (!is_instruction_node && node.type() != pugi::node_comment) return;  // white space
        const auto text = with_line_feeds(node.value());
        if (is_instruction_node ? !is_instruction(node.name(), text) : !is_comment(text)) {
            fail(node, is_instruction_node ? "malformed processing instruction" : "malformed comment");
        }
        if (is_instruction_node ? !options_.processing_instructions : !options_.comments) return;
        event_code(other::note, count, others);
        w_.bits(is_instruction_node, options_.comments && options_.processing_instructions ? 1 : 0);
        if (is_instruction_node) names::literal(w_, node.name(), 0);
        names::literal(w_, text, 0);
    }

    void doctype_event(pugi::xml_node node, std::size_t count, const other_events& others) {
        const auto type = read_doctype(with_line_feeds(node.value()));
        if (!type) fail(node, "malformed DTD");
        // It could define entities and default values.
        if (!options_.dtd && !type->text.empty()) fail(node, "an internal DTD is not supported, unless the options keep it");
        if (!event_code(other::doctype, count, others)) return;
        has_doctype_ = true;
        for (const auto& text : {type->name, type->public_id, type->system_id, type->text}) names::literal(w_, text, 0);
    }

    // --- reading XML

    std::string text(pugi::xml_node node, std::string_view raw) const {
        if (auto out = unescaped(raw, [](auto, auto&) { return false; })) return *std::move(out);
        fail(node, std::format("invalid character or unknown entity in '{}'", shortened(raw)));
    }

    qname resolve(pugi::xml_node node, std::string_view name, bool is_attribute) const {
        const auto prefix = prefix_of(name);
        const std::string local(name.contains(':') ? name.substr(prefix.size() + 1) : name);
        if (is_attribute && prefix.empty()) return {"", local};
        const auto uri = schema::lookup(node, prefix);
        if (!uri && !prefix.empty()) fail(node, std::format("the prefix '{}' is not declared", prefix));
        return {uri ? text(node, *uri) : "", local};
    }
    qname name_of(pugi::xml_node node) const { return resolve(node, node.name(), false); }

    attribute_list attributes(pugi::xml_node node) const {
        attribute_list out;
        for (const auto a : node.attributes()) {
            const std::string_view name = a.name();
            if (name == "xmlns" || name.starts_with("xmlns:")) {
                if (options_.prefixes) out.declarations.push_back(a);
                continue;
            }
            auto resolved = resolve(node, name, true);
            attribute found{resolved, prefix_of(name), text(node, a.value())};
            if (resolved == xsi_type) {
                out.type = std::move(found);
            } else if (resolved == xsi_nil && is_boolean(found.value)) {
                out.nil = std::move(found);
            } else if (is_schema_location(resolved)) {
                continue;
            } else if (resolved.uri == xsi && !may_deviate_) {
                fail(node, resolved == xsi_nil
                               ? std::format("xsi:nil is '{}', which is not a boolean", shortened(found.value))
                               : std::format("unknown attribute xsi:{}", resolved.local));
            } else {
                out.others.push_back(std::move(found));
            }
        }
        if (options_.prefixes && node == contained_) inherit(node, out.declarations);
        // An xsi:nil that is not a boolean comes first, like any other.
        std::ranges::sort(out.others, {}, [](const attribute& a) { return std::pair(a.name != xsi_nil, a.name); });
        const auto twice = std::ranges::adjacent_find(out.others, {}, &attribute::name);
        if (twice != out.others.end()) fail(node, std::format("two attributes '{}'", twice->name.local));
        return out;
    }
    /// Adds the namespaces that are declared further out, for an element that must make sense on its own.
    static void inherit(pugi::xml_node node, std::vector<pugi::xml_attribute>& declarations) {
        const auto own = std::ssize(declarations);
        std::set<std::string_view> known;
        for (const auto a : declarations) known.insert(a.name());
        while ((node = node.parent())) {
            for (const auto a : node.attributes()) {
                const std::string_view name = a.name();
                if (name != "xmlns" && !name.starts_with("xmlns:")) continue;
                if (known.insert(name).second) declarations.push_back(a);
            }
        }
        // xmlns="" further out only hid others: without any, there is no default namespace.
        const auto hides = [](pugi::xml_attribute a) { return *a.value() == '\0'; };
        declarations.erase(std::remove_if(declarations.begin() + own, declarations.end(), hides), declarations.end());
    }
    static bool is_true(const attribute& nil) { return trimmed(nil.value) == "true" || trimmed(nil.value) == "1"; }

    /// White space next to an element, comment or processing instruction means nothing, and is left
    /// out unless `keep_blank`.
    std::vector<piece> pieces(pugi::xml_node node, bool keep_blank) const {
        std::vector<piece> out;
        const auto add_text = [&](std::string more) {
            if (more.empty()) return;
            if (out.empty() || out.back().what != piece::kind::text) out.push_back({piece::kind::text});
            out.back().text += more;
        };
        for (const auto child : node.children()) {
            if (child.type() == pugi::node_pcdata) {
                const auto entity = [&](std::string_view name, std::string& before) {
                    if (!has_doctype_ || !is_xml_name(name)) return false;
                    add_text(std::exchange(before, {}));
                    out.push_back({piece::kind::entity, std::string(name)});
                    return true;
                };
                auto last = unescaped(child.value(), entity);
                if (!last) text(node, child.value());  // fails
                add_text(*std::move(last));
            } else if (child.type() == pugi::node_cdata) {
                if (!is_xml_text(child.value())) fail(node, "invalid character");
                add_text(child.value());
            } else if (child.type() == pugi::node_element) {
                out.push_back({piece::kind::element, {}, child});
            } else if (child.type() == pugi::node_pi ? options_.processing_instructions : options_.comments) {
                out.push_back({piece::kind::note, {}, child});
            }
        }
        if (keep_blank) return out;
        std::vector<piece> kept;
        for (std::size_t i = 0; i < out.size(); ++i) {
            const bool is_between = (i > 0 && out[i - 1].is_markup()) || (i + 1 < out.size() && out[i + 1].is_markup());
            if (out[i].what != piece::kind::text || !is_between || !is_blank(out[i].text)) kept.push_back(out[i]);
        }
        return kept;
    }

    /// The same for an element with a value: at most one text.
    std::vector<piece> value_pieces(pugi::xml_node node) const {
        auto out = pieces(node, true);
        const auto is_empty = [](const piece& p) { return p.what == piece::kind::text && is_blank(p.text); };
        const auto is_text = [](const piece& p) { return p.what == piece::kind::text && !is_blank(p.text); };
        const bool has_entity = std::ranges::contains(out, piece::kind::entity, &piece::what);
        if (!has_entity && std::ranges::any_of(out, is_text)) std::erase_if(out, is_empty);
        if (!may_deviate_ && std::ranges::count(out, piece::kind::text, &piece::what) > 1) {
            fail(node, "a comment or processing instruction splits the value");
        }
        return out;
    }

    /// Whether a value can be written as one of its type. The others are strings.
    bool fits(pugi::xml_node node, const particle& p, std::string_view text) {
        const auto& type = *p.type.simple;
        if (values::needs_prefixes(type) && options_.prefixes) {
            for (auto rest = text; type.qualified || type.base == schema::kind::list;) {
                const auto word = next_word(rest);
                if (word.empty()) break;
                const auto prefix = prefix_of(word);
                if (!prefix.empty() && !schema::lookup(node, prefix)) return false;
            }
        }
        return options_.lexical_values || values::can_write(*types_.of(p), text, representations_);
    }

    /// `in_structure`: not grouped with other values, because it changes the grammar.
    void value(pugi::xml_node node, const particle& p, const qname& of, const std::string& raw, bool in_structure = false) {
        const auto& type = *p.type.simple;
        if (values::needs_prefixes(type)) {
            if (!options_.prefixes) {
                fail(node, "xs:QName and xs:NOTATION need the prefixes of the document, which the options must keep");
            }
            for (auto rest = std::string_view(raw); type.qualified || type.base == schema::kind::list;) {
                const auto word = next_word(rest);
                if (word.empty()) break;
                resolve(node, word, false);
            }
        }
        in_structure ? put_now(of, {node, types_.of(p), raw}) : put(of, {node, types_.of(p), raw});
        if (!may_deviate_ && !has_fixed_value(p, raw)) fail(node, std::format("must have the fixed value '{}'", *p.default_value));
    }

    // --- parts that both kinds of elements have

    /// The namespaces that an element declares.
    void declarations(pugi::xml_node node, const std::vector<pugi::xml_attribute>& all, std::size_t count,
                      const other_events& others) {
        std::set<std::string> seen;
        for (const auto a : all) {
            const std::string_view name = a.name();
            const std::string prefix(name == "xmlns" ? "" : name.substr(6));
            const auto uri = text(node, a.value());
            const bool is_reserved = prefix == "xmlns" || uri == "http://www.w3.org/2000/xmlns/" ||
                                     (prefix == "xml") != (uri == name_table::xml);
            if (is_reserved || (uri.empty() && !prefix.empty()) || (!prefix.empty() && !is_xml_name(prefix))) {
                fail(node, std::format("'{}' cannot stand for the namespace '{}'", name, uri));
            }
            if (!seen.insert(prefix).second) fail(node, std::format("two attributes '{}'", name));
            event_code(other::declaration, count, others);
            names_.write_declaration(w_, uri, prefix);
            w_.bits(prefix == prefix_of(node.name()), 1);
        }
    }

    void attribute_prefix(const attribute& a) {
        if (options_.prefixes) names_.write_prefix(w_, a.name.uri, a.prefix);
    }

    /// Writes the value of xsi:type.
    qname type_name(pugi::xml_node node, const attribute& type) {
        const std::string text(trimmed(type.value));
        const auto name = resolve(node, text, false);
        if (!is_xml_name(name.local)) fail(node, std::format("xsi:type is '{}', which is not a name", shortened(text)));
        attribute_prefix(type);
        if (options_.lexical_values) {
            if (!options_.prefixes) fail(node, "to keep the value of xsi:type, the options must keep the prefixes too");
            put_now(xsi_type, {node, nullptr, text});
        } else {
            names_.write(w_, name);
            if (options_.prefixes) names_.write_prefix(w_, name.uri, prefix_of(text));
        }
        return name;
    }

    // --- elements that can be read on their own

    strings new_strings() const {
        return {options_.value_max_length, options_.value_partition_capacity, options_.lexical_values};
    }

    bool starts_contained(pugi::xml_node node) const {
        if (options_.self_contained_elements.empty() || node == contained_) return false;
        const auto name = name_of(node);
        return std::ranges::contains(options_.self_contained_elements, xml_name{name.uri, name.local});
    }

    /// A fragment inside of the stream, which knows nothing about the rest (EXI 8.4.3 and 8.5.4.4.1).
    /// `p` is how the schema declares it here, if it does.
    void contained(pugi::xml_node node, const particle* p) {
        const auto name = name_of(node);
        const auto& roots = codec_.roots(content::fragment);
        const auto known = roots.codes.find(name);
        const bool is_known = known != roots.codes.end();
        auto count = roots.codes.size() + 2;
        const auto others = outside(options_, false);

        auto names_outside = std::exchange(names_, names(codec_.names));
        auto strings_outside = std::exchange(strings_, strings_.fresh());
        auto learned_outside = std::exchange(learned_, {});
        w_.skip_to_byte();
        event_code(is_known ? known->second : roots.codes.size(), count, others);
        if (!is_known) names_.write(w_, name);
        if (options_.prefixes) names_.write_prefix(w_, name.uri, prefix_of(node.name()));
        contained_ = node;
        if (is_known) {
            const auto& general = codec_.root(name, content::fragment);
            declared(node, p && general.type ? *p : general);  // the same type, but default values can differ
        } else {
            any(node, name);
        }
        if (!is_known && !codec_.informed) ++count;  // as in run()
        event_code(count - 1, count, others);
        w_.skip_to_byte();
        names_ = std::move(names_outside);
        strings_ = std::move(strings_outside);
        learned_ = std::move(learned_outside);
    }

    // --- elements that the schema declares

    void declared(pugi::xml_node node, const particle& p) {
        if (!p.type) fail(node, reason(p));
        if (starts_contained(node)) {
            check_supported(node, p.type);
            const auto& g = codec_.grammar_of(p.type, false);
            event_code(other::self_contained, g.at(0).productions.size(), undeclared(options_, g, 0, false, {}));
            return contained(node, &p);
        }
        typed(node, p, p.type, attributes(node), false);
    }

    /// `type` is that of p, or the one that xsi:type `has_type` already changed it to.
    void typed(pugi::xml_node node, const particle& p, type_ref type, const attribute_list& a, bool has_type) {
        if (++depth_ > max_depth) fail(node, std::format("more than {} levels of elements", max_depth));
        check_supported(node, type);
        const auto* g = &codec_.grammar_of(type, false);
        auto e = has_type ? exits{} : exits_of(codec_, options_, type, p);
        const auto first_event = [&](other what, std::string_view name) {
            const auto& s = g->at(0);
            if (event_code(what, s.productions.size(), undeclared(options_, *g, 0, false, e))) return;
            fail(node, std::format("strict EXI does not allow {} here", name));
        };
        if (!a.declarations.empty()) {
            declarations(node, a.declarations, g->at(0).productions.size(), undeclared(options_, *g, 0, false, e));
        }
        if (a.type) {
            const auto name = resolve(node, trimmed(a.type->value), false);
            auto target = codec_.schemas.find_type(name);
            if (!target && !may_deviate_) {
                fail(node, std::format("xsi:type names the unknown type '{}'", shortened(a.type->value)));
            }
            if (!may_deviate_ && !is_derived(target, type)) {
                fail(node, std::format("the type '{}' is not derived from that of the schema", shortened(a.type->value)));
            }
            if (!options_.strict || e.has_subtypes || target != type) {  // otherwise it says nothing
                first_event(other::type, "xsi:type");
                type_name(node, *a.type);
                if (target) type = std::move(target);
                check_supported(node, type);
                g = &codec_.grammar_of(type, false);
                e = {};
            }
        }
        if (type.complex && type.complex->abstract && !may_deviate_) {
            fail(node, std::format("the type '{}' is abstract, so xsi:type must name another", type.complex->name.local));
        }
        if (a.nil && !p.nillable && !may_deviate_) fail(node, "xsi:nil is only for elements that the schema declares as nillable");
        const bool nil = a.nil && is_true(*a.nil);
        if (nil || (a.nil && options_.lexical_values)) {  // otherwise "false" says nothing
            first_event(other::nil, "xsi:nil");
            attribute_prefix(*a.nil);
            static const particle boolean = [] {
                schema::schema_set types;
                return particle{.type = types.find_type({std::string(schema::xs), "boolean"})};
            }();
            value(node, boolean, xsi_nil, a.nil->value, true);
            if (nil) e = {};
        }
        auto as = p;
        as.type = type;
        structure(node, as, codec_.grammar_of(type, nil), e, a.others, nil);
        --depth_;
    }

    void check_supported(pugi::xml_node node, const type_ref& type) const {
        if (type.complex && !type.complex->why.empty()) fail(node, type.complex->why);
    }

    /// `p` is the element, with the type that it has here.
    void structure(pugi::xml_node node, const particle& p, automaton& g, exits e, const std::vector<attribute>& others,
                   bool nil) {
        const auto spaces_outside = note_spaces(others);
        std::size_t at = 0;
        bool started = false;            // the content
        std::vector<std::size_t> items;  // the leaves that occurred
        const auto element_name = name_of(node);
        const auto take = [&](std::size_t code) -> const production& {
            const auto& s = g.at(at);
            event_code(code, s.productions.size(), undeclared(options_, g, at, started, e));
            at = g.follow(at, code);
            return s.productions[code];
        };
        const auto take_other = [&](other what) {
            return event_code(what, g.at(at).productions.size(), undeclared(options_, g, at, started, e));
        };
        const auto expect = [&](event what) {
            const auto code = code_of(g.at(at), what);
            if (!code) fail(node, std::format("expected {}", expected(g.at(at))));
            return *code;
        };

        for (const auto& a : others) {
            const auto code = a.name == xsi_nil ? std::nullopt : find(g.at(at), g.type(), a.name, true);
            if (may_deviate_ && deviating_attribute(node, a, g, at, code, take_other)) continue;
            if (!code) {
                fail(node, std::format("unexpected attribute '{}', expected {}", a.name.local, expected(g.at(at))));
            }
            const auto& s = take(*code);
            if (s.what == event::attribute) {
                attribute_prefix(a);
                value(node, *s.of, a.name, a.value);
                continue;
            }
            s.uri ? names_.write_local(w_, a.name) : names_.write(w_, a.name);
            attribute_prefix(a);
            if (const auto known = codec_.schemas.find_attribute(a.name)) {
                value(node, *known, a.name, a.value);
            } else {
                put(a.name, {node, nullptr, a.value});
            }
        }

        const bool has_value = g.has_value();
        const auto before_other = [&] {  // the content starts with something that the schema does not know
            if (!g.at(at).in_content && !may_deviate_) fail(node, std::format("expected {}", expected(g.at(at))));
            if (!std::exchange(started, true)) at = g.content_start();
        };
        for (const auto& [what, content, child] : has_value ? value_pieces(node) : pieces(node, g.type().mixed && keeps_blank())) {
            if (!w_.ok()) return;
            if (what == piece::kind::note) {
                const auto count = g.at(at).productions.size();
                const auto all = undeclared(options_, g, at, started, e);
                before_other();
                note(child, count, all);
                continue;
            }
            if (nil) {
                if (what == piece::kind::text && is_blank(content)) continue;
                if (!may_deviate_) fail(node, "must be empty, because of xsi:nil");
            }
            if (has_value && may_deviate_ && what == piece::kind::text) {
                const auto code = code_of(g.at(at), event::value);
                const auto* const of = code ? g.at(at).productions[*code].of : nullptr;
                if (content.empty()) continue;
                if (of && fits(node, of->type ? *of : p, content)) {
                    take(*code);
                    value(node, of->type ? *of : p, element_name, content);
                    started = true;
                    continue;
                }
            }
            if (has_value && !may_deviate_) {
                if (what == piece::kind::element) fail(child, std::format("'{}' only allows text", node.name()));
                if (what == piece::kind::entity) fail(node, std::format("the entity '{}' would hide the value", content));
                const auto code = expect(event::value);
                if (content.empty()) continue;
                const auto& of = *g.at(at).productions[code].of;
                take(code);
                value(node, of.type ? of : p, element_name, content);
                started = true;
                continue;
            }
            if (what == piece::kind::entity) {
                if (!g.type().mixed && !may_deviate_) {
                    fail(node, std::format("the entity '{}' could hide anything", content));
                }
                take_other(other::entity);
                before_other();
                names::literal(w_, content, 0);
                continue;
            }
            if (what == piece::kind::text) {
                if (!g.type().mixed && !has_value && is_blank(content)) continue;
                const auto code = code_of(g.at(at), event::text);
                if (!code && may_deviate_) {
                    take_other(other::text);
                    before_other();
                    put(element_name, {node, nullptr, content});
                    continue;
                }
                if (!code) {
                    fail(node, g.type().mixed ? std::format("expected {}", expected(g.at(at)))
                                              : std::format("unexpected text '{}'", shortened(trimmed(content))));
                }
                take(*code);
                started = true;
                put(element_name, {node, nullptr, content});
                continue;
            }
            const auto name = name_of(child);
            const auto next = find(g.at(at), g.type(), name, false);
            if (!next && may_deviate_) {
                take_other(other::element);
                before_other();
                names_.write(w_, name);
                if (options_.prefixes) names_.write_prefix(w_, name.uri, prefix_of(child.name()));
                any(child, name);
                continue;
            }
            if (!next) {
                fail(child, std::format("'{}' in the namespace '{}' is not allowed here, expected {}", name.local,
                                        name.uri, expected(g.at(at))));
            }
            const auto& s = take(*next);
            started = true;
            items.push_back(s.item);
            if (s.what == event::any_element) s.uri ? names_.write_local(w_, name) : names_.write(w_, name);
            if (options_.prefixes) names_.write_prefix(w_, name.uri, prefix_of(child.name()));
            if (s.what == event::element) {
                declared(child, *s.of);
            } else {
                any(child, name);
            }
        }
        if (may_deviate_) {
            const auto code = code_of(g.at(at), event::end);
            code ? static_cast<void>(take(*code)) : static_cast<void>(take_other(other::end));
            keep_spaces_ = spaces_outside;
            return;
        }
        if (const auto code = code_of(g.at(at), event::value)) {  // it is empty
            const auto& known = *g.at(at).productions[*code].of;
            const auto& of = known.type ? known : p;
            const bool is_valid = accepts_empty(of);
            if (is_valid && take_other(other::end)) {  // Canonical EXI 4.3.1, as in engine/codec.hpp
                keep_spaces_ = spaces_outside;
                return;
            }
            take(*code);
            started = true;
            value(node, of, element_name, is_valid ? of.default_value.value_or("") : "");
        }
        if (const auto wrong = nil ? "" : check_all(g, items); !wrong.empty()) fail(node, wrong);
        take(expect(event::end));
        keep_spaces_ = spaces_outside;
    }

    /// Writes an attribute that is not declared at this place, or does not have a value of its type.
    /// Returns false for any other.
    bool deviating_attribute(pugi::xml_node node, const attribute& a, automaton& g, std::size_t& at,
                             std::optional<std::size_t> code, const auto& take_other) {
        const auto& s = g.at(at);
        const bool is_declared = code && s.productions[*code].what == event::attribute;
        const auto global = is_declared || a.name.uri == xsi ? std::nullopt : codec_.schemas.find_attribute(a.name);
        const auto* const of = is_declared ? s.productions[*code].of : global ? &*global : nullptr;
        const bool is_typed = of ? fits(node, *of, a.value) : a.name != xsi_nil;
        if (code && is_typed) return false;
        take_other(is_typed ? other::attribute : other::untyped_attribute);
        if (!is_typed) {
            const auto count = untyped_attributes(s);
            w_.bits(static_cast<std::uint32_t>(is_declared ? *code : count - 1), schema::code_width(count));
        }
        if (is_declared) at = g.follow(at, *code);
        if (!is_declared) names_.write(w_, a.name);
        attribute_prefix(a);
        is_typed && of ? value(node, *of, a.name, a.value) : put(a.name, {node, nullptr, a.value});
        return true;
    }

    /// Whether white space next to elements means something.
    bool keeps_blank() const { return options_.lexical_values || keep_spaces_; }

    /// Obeys xml:space. Returns what was in force before.
    bool note_spaces(const std::vector<attribute>& all) {
        const auto before = keep_spaces_;
        const auto found = std::ranges::find(all, xml_space, &attribute::name);
        if (found != all.end()) keep_spaces_ = found->value == "preserve";
        return before;
    }

    // --- elements that a wildcard lets through, or that have no schema

    void any(pugi::xml_node node, const qname& name) {
        if (const auto* p = codec_.global(name)) return declared(node, *p);
        if (starts_contained(node)) {
            event_code(other::self_contained, learned_[name].start.known.size(), built_in::events(options_, false));
            return contained(node, nullptr);
        }
        if (++depth_ > max_depth) fail(node, std::format("more than {} levels of elements", max_depth));
        auto& g = learned_[name];  // stays valid when others are added
        const auto a = attributes(node);
        bool started = false;  // the content
        const auto take_other = [&](other what) {
            const auto& s = started ? g.content : g.start;
            event_code(what, s.known.size(), built_in::events(options_, started));
        };
        /// Writes the name too.
        const auto take = [&](built_in::entry entry, other what) {
            auto& s = started ? g.content : g.start;
            if (const auto code = s.code(entry)) {
                return event_code(*code, s.known.size(), built_in::events(options_, started));
            }
            take_other(what);
            if (what == other::attribute || what == other::element) names_.write(w_, entry.name);
            s.known.push_back(std::move(entry));
        };
        declarations(node, a.declarations, g.start.known.size(), built_in::events(options_, false));
        if (a.type) {
            take({event::attribute, xsi_type}, other::attribute);
            const auto type_name_here = type_name(node, *a.type);
            if (const auto type = codec_.informed ? codec_.schemas.find_type(type_name_here) : type_ref{}) {
                auto rest = a;
                rest.type.reset();
                rest.declarations.clear();
                typed(node, {.name = name, .type = type, .nillable = !options_.strict}, type, rest, true);
                --depth_;
                return;
            }
        }
        const auto attribute_event = [&](const attribute& found, std::string_view text) {
            take({event::attribute, found.name}, other::attribute);
            attribute_prefix(found);
            put(found.name, {node, nullptr, std::string(text)});
        };
        if (a.nil) attribute_event(*a.nil, options_.lexical_values ? a.nil->value : is_true(*a.nil) ? "true" : "false");
        for (const auto& found : a.others) attribute_event(found, found.value);
        const auto spaces_outside = note_spaces(a.others);
        for (const auto& [what, content, child] : pieces(node, keeps_blank())) {
            if (!w_.ok()) return;
            switch (what) {
                case piece::kind::text:
                    take({event::text}, other::text);
                    started = true;
                    put(name, {node, nullptr, content});
                    break;
                case piece::kind::entity:
                    take_other(other::entity);
                    started = true;
                    names::literal(w_, content, 0);
                    break;
                case piece::kind::note:
                    note(child, (started ? g.content : g.start).known.size(), built_in::events(options_, started));
                    started = true;
                    break;
                case piece::kind::element: {
                    const auto child_name = name_of(child);
                    take({event::element, child_name}, other::element);
                    started = true;
                    if (options_.prefixes) names_.write_prefix(w_, child_name.uri, prefix_of(child.name()));
                    any(child, child_name);
                    break;
                }
            }
        }
        take({event::end}, other::end);
        keep_spaces_ = spaces_outside;
        --depth_;
    }

    xml_codec::state& codec_;
    const exi_options& options_;
    const bool may_deviate_ = allows_deviations(options_);  // from the schema
    std::string_view source_;
    bit_writer& w_;
    std::vector<std::size_t>& stream_ends_;
    value_channels<pending> block_{};
    representations representations_;
    names names_;
    strings strings_;
    value_types types_;
    std::map<qname, built_in> learned_{};
    std::size_t depth_ = 0;
    pugi::xml_node contained_{};  // the latest one that was started as self-contained
    bool has_doctype_ = false;
    bool keep_spaces_ = false;  // because of xml:space
};

}  // namespace

void encode_body(xml_codec::state& codec, const exi_options& options, std::string_view source,
                 const pugi::xml_document& document, content what, bit_writer& w,
                 std::vector<std::size_t>& stream_ends) {
    encoder(codec, options, source, w, stream_ends).run(document, what);
}

}  // namespace mexido
