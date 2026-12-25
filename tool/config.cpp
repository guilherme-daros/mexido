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
                else if (word == "header") out.options.in_header = true;
                else if (word == "cookie") out.options.cookie = true;
                else if (word.starts_with("schema-id=")) out.options.schema_id = word.substr(10);
                else fail(std::format("message classes do not have the option '{}'", word));
            }
        } else {
            fail(std::format("unknown directive '{}'", directive));
        }
    }
    if (out.targets.empty()) throw schema::schema_error(std::format("{}: names no schema", file.string()));
    return out;
}

}  // namespace mexido::generator
