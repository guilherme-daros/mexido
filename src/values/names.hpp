#pragma once

// Names that no schema position implies: values of xsi:type, and what wildcards let through. EXI
// numbers the namespaces, and the local names and prefixes of each (EXI 7.3), and both sides add new
// ones.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "mexido/engine/codec.hpp"
#include "schema/grammar.hpp"
#include "schema/xsd.hpp"
#include "values/text.hpp"

namespace mexido {

class name_table {
public:
    /// Without schema: only the names that EXI itself starts with.
    name_table() : uris_{"", xml, xsi}, locals_{{}, {"base", "id", "lang", "space"}, {"nil", "type"}} {}

    explicit name_table(const std::map<std::string, std::set<std::string>>& declared) {
        constexpr std::string_view xsi_names[]{"nil", "type"}, xml_names[]{"base", "id", "lang", "space"};
        constexpr std::string_view xs_names[]{
            "ENTITIES", "ENTITY", "ID", "IDREF", "IDREFS", "NCName", "NMTOKEN", "NMTOKENS", "NOTATION", "Name", "QName",
            "anySimpleType", "anyType", "anyURI", "base64Binary", "boolean", "byte", "date", "dateTime", "decimal",
            "double", "duration", "float", "gDay", "gMonth", "gMonthDay", "gYear", "gYearMonth", "hexBinary", "int",
            "integer", "language", "long", "negativeInteger", "nonNegativeInteger", "nonPositiveInteger",
            "normalizedString", "positiveInteger", "short", "string", "time", "token", "unsignedByte", "unsignedInt",
            "unsignedLong", "unsignedShort"};
        std::map<std::string, std::set<std::string>> all = declared;
        uris_ = {"", xml, xsi, std::string(schema::xs)};  // EXI D.1
        all[xml].insert(std::begin(xml_names), std::end(xml_names));
        all[xsi].insert(std::begin(xsi_names), std::end(xsi_names));
        all[uris_[3]].insert(std::begin(xs_names), std::end(xs_names));
        for (const auto& [uri, names] : all) {
            if (!std::ranges::contains(uris_, uri)) uris_.push_back(uri);
        }
        for (const auto& uri : uris_) locals_.emplace_back(all[uri].begin(), all[uri].end());
    }

    static constexpr const char* xml = "http://www.w3.org/XML/1998/namespace";
    static constexpr const char* xsi = "http://www.w3.org/2001/XMLSchema-instance";

private:
    friend class names;
    std::vector<std::string> uris_;
    std::vector<std::vector<std::string>> locals_;  // sorted, one list per namespace
};

/// Texts that get numbers in the order in which they are added.
class numbered {
public:
    numbered() = default;
    numbered(numbered&&) = default;
    numbered& operator=(numbered&&) = default;

    std::size_t size() const { return texts_.size(); }
    const std::string& operator[](std::size_t number) const { return *texts_[number]; }
    /// size() if it is not there.
    std::size_t find(const std::string& text) const {
        const auto at = numbers_.find(text);
        return at == numbers_.end() ? size() : at->second;
    }
    void add(const std::string& text) {
        if (const auto [at, added] = numbers_.try_emplace(text, size()); added) texts_.push_back(&at->first);
    }

private:
    std::map<std::string, std::size_t> numbers_{};
    std::vector<const std::string*> texts_{};  // stay where they are in the map
};

/// The state of the tables within one document.
class names {
public:
    explicit names(const name_table& start) : start_(&start) {}

    void write(bit_writer& w, const schema::qname& name) {
        write_uri(w, name.uri);
        write_local(w, name);
    }

    /// EXI 7.1.7: which of the prefixes of this namespace. Returns whether it is one of them; if
    /// not, a declaration that follows must tell.
    bool write_prefix(bit_writer& w, const std::string& uri, std::string_view prefix) {
        const auto& known = prefixes_[uri];
        const auto at = std::ranges::find(known, prefix);
        const auto index = at == known.end() ? 0 : at - known.begin();
        w.bits(static_cast<std::uint32_t>(index), schema::code_width(std::max<std::size_t>(known.size(), 1)));
        return at != known.end();
    }

    /// The content of an NS event.
    void write_declaration(bit_writer& w, const std::string& uri, const std::string& prefix) {
        write_uri(w, uri);
        auto& known = prefixes_[uri];
        const auto at = std::ranges::find(known, prefix) - known.begin();
        const bool is_new = at == std::ssize(known);
        w.bits(is_new ? 0 : static_cast<std::uint32_t>(at + 1), schema::code_width(known.size() + 1));
        if (!is_new) return;
        literal(w, prefix, 0);
        known.push_back(prefix);
    }

    /// When the namespace is known from the grammar.
    void write_local(bit_writer& w, const schema::qname& name) {
        const auto uri = find(start_->uris_, new_uris_, name.uri);
        const auto& start = start_of(uri);
        auto& added = new_locals_[uri];
        const auto known = std::ranges::lower_bound(start, name.local);
        auto found = known != start.end() && *known == name.local
                         ? static_cast<std::size_t>(known - start.begin())
                         : start.size() + added.find(name.local);
        const auto count = start.size() + added.size();
        if (found < count) {
            w.uinteger(0);
            return w.bits(static_cast<std::uint32_t>(found), schema::code_width(count));
        }
        literal(w, name.local, 1);
        added.add(name.local);
    }

    schema::qname read(bit_reader& r) {
        const auto uri = read_uri(r);
        return r.ok() ? read_local(r, uri) : schema::qname{};
    }

    /// Null if the namespace does not have a prefix yet.
    std::optional<std::string> read_prefix(bit_reader& r, const std::string& uri) {
        const auto& known = prefixes_[uri];
        if (known.empty()) return std::nullopt;
        const auto index = r.bits(schema::code_width(known.size()));
        if (index >= known.size()) r.fail(errc::value_out_of_range);
        return r.ok() ? known[index] : "";
    }

    /// The content of an NS event: namespace and prefix.
    std::pair<std::string, std::string> read_declaration(bit_reader& r) {
        auto uri = read_uri(r);
        if (!r.ok()) return {};
        auto& known = prefixes_[uri];
        const auto index = r.bits(schema::code_width(known.size() + 1));
        if (index > known.size()) r.fail(errc::value_out_of_range);
        if (!r.ok()) return {};
        if (index > 0) return {std::move(uri), known[index - 1]};
        auto prefix = read_literal(r);
        if (r.ok() && std::ranges::contains(known, prefix)) r.fail(errc::invalid_content);
        known.push_back(prefix);
        return {std::move(uri), std::move(prefix)};
    }

    schema::qname read_local(bit_reader& r, const std::string& uri) {
        const auto which = find(start_->uris_, new_uris_, uri);
        const auto& start = start_of(which);
        auto& added = new_locals_[which];
        const auto count = start.size() + added.size();
        const auto length = r.uinteger();
        if (!r.ok()) return {};
        if (length == 0) {
            const std::size_t index = count == 0 ? 0 : r.bits(schema::code_width(count));
            if (index >= count) r.fail(errc::value_out_of_range);
            if (!r.ok()) return {};
            return {uri, index < start.size() ? start[index] : added[index - start.size()]};
        }
        auto local = read_characters(r, length - 1);
        if (!r.ok()) return {};
        if (std::ranges::binary_search(start, local) || added.find(local) != added.size()) {
            r.fail(errc::invalid_content);
        }
        added.add(local);
        return {uri, std::move(local)};
    }

    static void literal(bit_writer& w, std::string_view text, std::uint64_t extra) {
        std::uint32_t c = 0;
        std::uint64_t length = 0;
        for (auto rest = text; !rest.empty(); ++length) {
            if (!detail::next_character(rest, c)) return w.fail(errc::invalid_utf8);
        }
        w.uinteger(length + extra);
        while (!text.empty() && detail::next_character(text, c)) w.uinteger(c);
    }

    static std::string read_literal(bit_reader& r) {
        const auto length = r.uinteger();
        return read_characters(r, length);
    }

private:
    void write_uri(bit_writer& w, const std::string& uri) {
        const auto found = find(start_->uris_, new_uris_, uri);
        const auto count = start_->uris_.size() + new_uris_.size();
        w.bits(static_cast<std::uint32_t>(found == count ? 0 : found + 1), schema::code_width(count + 1));
        if (found != count) return;
        literal(w, uri, 0);
        new_uris_.add(uri);
    }

    std::string read_uri(bit_reader& r) {
        const auto count = start_->uris_.size() + new_uris_.size();
        const std::size_t index = r.bits(schema::code_width(count + 1));
        if (index > count) r.fail(errc::value_out_of_range);
        if (!r.ok()) return "";
        if (index > 0) {
            return index <= start_->uris_.size() ? start_->uris_[index - 1] : new_uris_[index - 1 - start_->uris_.size()];
        }
        auto uri = read_literal(r);
        if (r.ok() && find(start_->uris_, new_uris_, uri) != count) r.fail(errc::invalid_content);
        new_uris_.add(uri);
        return uri;
    }

    static std::size_t find(const std::vector<std::string>& start, const numbered& added, const std::string& text) {
        const auto at = std::ranges::find(start, text);
        if (at != start.end()) return static_cast<std::size_t>(at - start.begin());
        return start.size() + added.find(text);
    }

    const std::vector<std::string>& start_of(std::size_t uri) const {
        static const std::vector<std::string> empty;
        return uri < start_->locals_.size() ? start_->locals_[uri] : empty;
    }

    const name_table* start_;
    numbered new_uris_;
    std::map<std::size_t, numbered> new_locals_;  // by the number of the namespace
    std::map<std::string, std::vector<std::string>> prefixes_{    // by namespace (EXI D.2)
        {"", {""}}, {name_table::xml, {"xml"}}, {name_table::xsi, {"xsi"}}};
};

}  // namespace mexido
