#include "config.hpp"

#include <format>
#include <fstream>
#include <sstream>

namespace mexido::generator {

bool matches(std::string_view pattern, std::string_view name) {
    const auto star = pattern.find('*');
    if (star == pattern.npos) return pattern == name;
    if (!name.starts_with(pattern.substr(0, star))) return false;
    for (auto rest = star; rest <= name.size(); ++rest) {
        if (matches(pattern.substr(star + 1), name.substr(rest))) return true;
    }
    return false;
}

xml_name read_name(std::string_view text) {
    if (text.starts_with("xs:")) return {std::string(schema::xs), std::string(text.substr(3))};
    const auto end = text.starts_with('{') ? text.find('}') : text.npos;
    if (end == text.npos) return {"", std::string(text)};
    return {std::string(text.substr(1, end - 1)), std::string(text.substr(end + 1))};
}

std::optional<type_representation> read_representation(std::string_view text) {
    const auto at = text.rfind('=');
    if (at == text.npos) return std::nullopt;
    return type_representation{read_name(text.substr(0, at)), std::string(text.substr(at + 1))};
}

config read_config(const std::filesystem::path& file) {
    std::ifstream in(file);
    if (!in) throw schema::schema_error(std::format("cannot read {}", file.string()));
    config out;
    int number = 0;
    for (std::string line; std::getline(in, line);) {
        ++number;
        const auto fail = [&](std::string_view why) {
            throw schema::schema_error(std::format("{}:{}: {}", file.string(), number, why));
        };
        std::vector<std::string> words;
        std::istringstream split(line);
        for (std::string word; split >> word && word[0] != '#';) words.push_back(word);
        if (words.empty()) continue;

        const auto directive = words[0];
        words.erase(words.begin());
        if (directive == "namespace") {
            if (words.size() != 3) fail("expected: namespace <XML namespace> <C++ namespace> <header>");
            if (!words[2].ends_with(".hpp")) fail("the header must end in .hpp");
            out.units.push_back({words[0] == "-" ? "" : words[0], words[1], words[2]});
        } else if (directive == "opaque") {
            if (words.size() < 2) fail("expected: opaque <XML namespace> <element>...");
            for (std::size_t i = 1; i < words.size(); ++i) out.opaque.insert({words[0], words[i]});
        } else if (directive == "schema") {
            if (words.size() != 1) fail("expected: schema <file>");
            out.targets.push_back({words[0]});
        } else if (directive == "message" || directive == "fragment") {
            if (out.targets.empty()) fail("a schema must come first");
            if (words.empty()) fail("expected at least one element");
            auto& list = directive == "message" ? out.targets.back().messages : out.targets.back().fragments;
            list.insert(list.end(), words.begin(), words.end());
        } else if (directive == "options") {
            for (const std::string_view word : words) {
                if (word == "strict") out.options.strict = true;
                else if (word == "byte-aligned") out.options.byte_aligned = true;
                else if (word == "compress") out.options.compression = true;
                else if (word == "pre-compress") out.options.pre_compression = true;
                else if (word == "header") out.options.in_header = true;
                else if (word == "cookie") out.options.cookie = true;
                else if (word.starts_with("schema-id=")) out.options.schema_id = word.substr(10);
                else if (word.starts_with("represent=")) {
                    const auto found = read_representation(word.substr(10));
                    if (!found) fail("expected: represent=<type>=<representation>");
                    out.options.representations.push_back(*found);
                } else fail(std::format("message classes do not have the option '{}'", word));
            }
        } else {
            fail(std::format("unknown directive '{}'", directive));
        }
    }
    if (out.targets.empty()) throw schema::schema_error(std::format("{}: names no schema", file.string()));
    return out;
}

}  // namespace mexido::generator
