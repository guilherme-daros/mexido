// The command line tool. See `usage`.

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <print>
#include <ranges>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <unistd.h>

#include "config.hpp"
#include "emit.hpp"
#include "mexido/xml/codec.hpp"
#include "schema/xsd.hpp"

namespace {

namespace fs = std::filesystem;
using mexido::schema_error;
using namespace std::string_view_literals;

constexpr std::string_view usage =
    "usage: mexido encode <schema.xsd> <document.xml> [options]    XML to EXI\n"
    "       mexido decode <schema.xsd> <document.exi> [options]    EXI to XML\n"
    "       mexido generate <config> [options]                     schemas to C++ message classes\n"
    "\n"
    "  --xsd-dir <dir>  where else to look for schemas; can be repeated\n"
    "\n"
    "encode and decode work without a schema if it is called 'none', or 'types' to know just the\n"
    "types of XML Schema. They read standard input if the document is '-', and take\n"
    "  --out <file>     default: standard output\n"
    "  --hex            the EXI side is hexadecimal text\n"
    "  --fragment       the document is any number of elements on their own, as signatures need it\n"
    "  --pretty         decode only: one element per line, indented\n"
    "  --list           decode only: where the self-contained elements are: first byte, size, name\n"
    "  --at <byte>      decode only: just the self-contained element that begins there\n"
    "\n"
    "and the options of EXI, which must be the same on both sides unless there is a --header:\n"
    "  --strict         smaller, but cannot write all that the schema does not declare\n"
    "  --validate       refuse documents that do not follow the schema, instead of writing what differs\n"
    "                   in a longer form\n"
    "  --byte-aligned   every number takes whole bytes\n"
    "  --compress       group similar values and apply DEFLATE; for large or many alike elements\n"
    "  --pre-compress   only group them, and leave DEFLATE to someone else\n"
    "  --block-size <n> how many values to group at a time; default: 1000000\n"
    "  --keep <list>    any of comments,pis,dtd,prefixes,lexical (values exactly as they were)\n"
    "  --strings        refer to strings that occurred before by a number\n"
    "  --string-capacity <n>, --string-length <n>    but only the last n, or up to n characters\n"
    "  --represent <type>=<other>    write values of a type like string, decimal, double, integer, ...\n"
    "                   A type is xs:decimal, {namespace}name or name\n"
    "  --self-contained               allow elements that can be read on their own\n"
    "  --contain <element>            and write these so: {namespace}name or name; can be repeated\n"
    "  --header         encode only: write these options into the header\n"
    "  --schema-id <id> with --header, also which schema it needs\n"
    "  --cookie         encode only: start with $EXI\n"
    "\n"
    "generate takes\n"
    "  --out <dir>      gets include/, src/ and grammars.txt; default: the folder of the config file\n"
    "  --check          write nothing; fail if a file is out of date\n";

struct usage_error : schema_error {
    using schema_error::schema_error;
};

/// The elements that match any of the patterns, sorted by name.
std::vector<std::string> select(const std::vector<std::string>& patterns, auto names, const std::string& uri) {
    std::set<std::string> out;
    for (const auto& pattern : patterns) {
        bool found = false;
        for (const auto& name : names) {
            if (name.uri != uri || !mexido::generator::matches(pattern, name.local)) continue;
            out.insert(name.local);
            found = true;
        }
        if (!found) throw schema_error(std::format("'{}' has no element {}", uri, pattern));
    }
    return {out.begin(), out.end()};
}

fs::path locate(const std::string& file, const std::vector<fs::path>& folders) {
    for (const auto& folder : folders) {
        if (fs::is_regular_file(folder / file)) return folder / file;
    }
    throw schema_error(std::format("cannot find the schema {}; use --xsd-dir", file));
}

struct options {
    std::vector<std::string> files{};  // arguments that are not options
    std::vector<fs::path> folders{};
    fs::path out{};
    std::set<std::string_view> flags{};
    std::optional<std::uint32_t> at{};
    mexido::exi_options exi{};
};

std::uint32_t number(std::string_view text) {
    std::uint32_t out = 0;
    const auto [stop, error] = std::from_chars(text.data(), text.data() + text.size(), out);
    if (error != std::errc{} || stop != text.data() + text.size()) {
        throw usage_error(std::format("'{}' is not a number", text));
    }
    return out;
}

/// An option of EXI. `next` gets its value.
bool read_exi_option(std::string_view arg, auto next, mexido::exi_options& out) {
    if (arg == "--strict") {
        out.strict = true;
    } else if (arg == "--validate") {
        out.validate = true;
    } else if (arg == "--byte-aligned") {
        out.byte_aligned = true;
    } else if (arg == "--compress") {
        out.compression = true;
    } else if (arg == "--pre-compress") {
        out.pre_compression = true;
    } else if (arg == "--block-size") {
        out.block_size = number(next().string());
    } else if (arg == "--strings") {
        out.value_partition_capacity = mexido::exi_options::unlimited;
    } else if (arg == "--string-capacity") {
        out.value_partition_capacity = number(next().string());
    } else if (arg == "--string-length") {
        out.value_max_length = number(next().string());
        if (out.value_partition_capacity == 0) out.value_partition_capacity = mexido::exi_options::unlimited;
    } else if (arg == "--represent") {
        const auto found = mexido::generator::read_representation(next().string());
        if (!found) throw usage_error("--represent needs <type>=<representation>");
        out.representations.push_back(*found);
    } else if (arg == "--self-contained") {
        out.self_contained = true;
    } else if (arg == "--contain") {
        out.self_contained = true;
        out.self_contained_elements.push_back(mexido::generator::read_name(next().string()));
    } else if (arg == "--header") {
        out.in_header = true;
    } else if (arg == "--schema-id") {
        out.schema_id = next().string();
    } else if (arg == "--cookie") {
        out.cookie = true;
    } else if (arg == "--keep") {
        const auto list = next().string();
        for (const auto part : list | std::views::split(',')) {
            const std::string_view word(part);
            if (word == "comments") out.comments = true;
            else if (word == "pis") out.processing_instructions = true;
            else if (word == "dtd") out.dtd = true;
            else if (word == "prefixes") out.prefixes = true;
            else if (word == "lexical") out.lexical_values = true;
            else throw usage_error(std::format("cannot keep '{}'", word));
        }
    } else {
        return false;
    }
    return true;
}

options parse(std::span<char* const> args, std::size_t files, const std::set<std::string_view>& flags) {
    options out;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string_view arg = args[i];
        const auto next = [&] {
            if (++i == args.size()) throw usage_error(std::format("{} needs a value", arg));
            return fs::path(args[i]);
        };
        if (arg == "--xsd-dir") {
            out.folders.push_back(next());
        } else if (arg == "--out") {
            out.out = next();
        } else if (arg == "--at" && flags.contains(arg)) {
            out.at = number(next().string());
        } else if (flags.contains(arg)) {
            out.flags.insert(arg);
        } else if (flags.contains("--hex") && read_exi_option(arg, next, out.exi)) {
            continue;
        } else if ((arg.starts_with('-') && arg != "-") || out.files.size() == files) {
            throw usage_error(std::format("unexpected argument '{}'", arg));
        } else {
            out.files.emplace_back(arg);
        }
    }
    if (out.files.size() < files) throw usage_error("a file name is missing");
    return out;
}

std::string read(const std::string& file) {
    const auto all = [](std::istream& in) { return std::string(std::istreambuf_iterator(in), {}); };
    if (file == "-") return all(std::cin);
    std::ifstream in(file, std::ios::binary);
    std::string text = in ? all(in) : "";
    if (!in || fs::is_directory(file)) throw schema_error(std::format("cannot read {}", file));
    return text;
}

void write(const fs::path& file, std::string_view text) {
    if (file.empty()) {
        std::cout << text << std::flush;
        if (!std::cout) throw schema_error("cannot write to standard output");
        return;
    }
    std::ofstream out(file, std::ios::binary);
    out << text;
    if (!out.flush()) throw schema_error(std::format("cannot write {}", file.string()));
}

std::string to_hex(std::string_view data) {
    std::string out;
    for (const char c : data) out += std::format("{:02x}", static_cast<unsigned char>(c));
    return out;
}

std::string from_hex(std::string_view text) {
    std::string digits, out;
    std::ranges::remove_copy_if(text, std::back_inserter(digits), [](char c) { return " \t\r\n"sv.contains(c); });
    const auto digit = [](char c) {
        const auto at = "0123456789abcdef"sv.find(c >= 'A' && c <= 'F' ? static_cast<char>(c | 0x20) : c);
        if (at == std::string_view::npos) throw mexido::document_error("the input is not hexadecimal");
        return static_cast<unsigned>(at);
    };
    if (digits.size() % 2 != 0) throw mexido::document_error("the input has an odd number of digits");
    for (std::size_t i = 0; i < digits.size(); i += 2) {
        out += static_cast<char>(digit(digits[i]) << 4 | digit(digits[i + 1]));
    }
    return out;
}

mexido::xml_codec make_codec(const options& o) {
    if (o.files[0] == "none") return mexido::xml_codec(mexido::without_schema::nothing, o.exi);
    if (o.files[0] == "types") return mexido::xml_codec(mexido::without_schema::xsd_types, o.exi);
    return mexido::xml_codec(o.files[0], o.folders, o.exi);
}

int encode(std::span<char* const> args) {
    const auto o = parse(args, 2, {"--hex", "--fragment"});
    const bool hex = o.flags.contains("--hex");
    if (o.out.empty() && !hex && isatty(STDOUT_FILENO)) throw usage_error("EXI is binary; use --out or --hex");
    auto codec = make_codec(o);
    const auto exi = codec.encode(read(o.files[1]), o.flags.contains("--fragment") ? mexido::content::fragment
                                                                                   : mexido::content::document);
    const std::string data(exi.begin(), exi.end());
    write(o.out, hex ? to_hex(data) + "\n" : data);
    return 0;
}

int decode(std::span<char* const> args) {
    const auto o = parse(args, 2, {"--hex", "--fragment", "--pretty", "--list", "--at"});
    auto codec = make_codec(o);
    auto data = read(o.files[1]);
    if (o.flags.contains("--hex")) data = from_hex(data);
    const std::vector<std::uint8_t> exi(data.begin(), data.end());
    const auto what = o.flags.contains("--fragment") ? mexido::content::fragment : mexido::content::document;
    const auto layout = o.flags.contains("--pretty") ? mexido::layout::pretty : mexido::layout::compact;
    if (o.flags.contains("--list")) {
        std::string lines;
        for (const auto& [name, begin, size] : codec.self_contained_elements(exi, what)) {
            lines += std::format("{} {} {}{}\n", begin, size, name.uri.empty() ? "" : "{" + name.uri + "}", name.local);
        }
        write(o.out, lines);
        return 0;
    }
    write(o.out, (o.at ? codec.decode_element(exi, *o.at, layout) : codec.decode(exi, what, layout)) + "\n");
    return 0;
}

int generate(std::span<char* const> args) {
    auto o = parse(args, 1, {"--check"});
    const fs::path config_file = o.files[0];
    auto& folders = o.folders;
    auto& out = o.out;
    const bool check = o.flags.contains("--check");
    folders.insert(folders.begin(), config_file.parent_path());
    if (out.empty()) out = config_file.parent_path();

    const auto config = mexido::generator::read_config(config_file);
    mexido::generator::emitter emitter(config.units, config.options);
    std::deque<mexido::schema::schema_set> all_schemas;  // the emitter refers to their types
    for (const auto& target : config.targets) {
        auto& schemas = all_schemas.emplace_back(locate(target.file, folders), folders, config.opaque);
        const auto& uri = schemas.target_namespace();
        emitter.add(schemas, select(target.messages, schemas.globals() | std::views::keys, uri),
                    select(target.fragments, schemas.declared() | std::views::keys, uri));
    }
    auto files = emitter.files();
    files["grammars.txt"] = emitter.dump();

    std::vector<std::string> outdated;
    for (const auto& [name, text] : files) {
        const auto path = out / name;
        std::ifstream in(path, std::ios::binary);
        if (in && std::string(std::istreambuf_iterator(in), {}) == text) continue;
        outdated.push_back(path.string());
        if (check) continue;
        if (path.has_parent_path()) fs::create_directories(path.parent_path());
        write(path, text);
    }
    if (check && !outdated.empty()) {
        std::println(stderr, "out of date:");
        for (const auto& name : outdated) std::println(stderr, "  {}", name);
        return 1;
    }
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    const std::span<char* const> args(argv, static_cast<std::size_t>(argc));
    try {
        if (args.size() < 2) throw usage_error("no command given");
        const std::string_view command = args[1];
        if (command == "--help" || command == "-h" || command == "help") {
            std::print("{}", usage);
            return 0;
        }
        if (command == "encode") return encode(args.subspan(2));
        if (command == "decode") return decode(args.subspan(2));
        if (command == "generate") return generate(args.subspan(2));
        throw usage_error(std::format("unknown command '{}'", command));
    } catch (const usage_error& e) {
        std::print(stderr, "mexido: {}\n\n{}", e.what(), usage);
        return 2;
    } catch (const std::exception& e) {
        std::println(stderr, "mexido: {}", e.what());
        return 1;
    }
}
