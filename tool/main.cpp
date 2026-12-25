// The command line tool. See `usage`.

#include <algorithm>
#include <cstdio>
#include <deque>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <iterator>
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
#include "mexido/xml.hpp"
#include "xsd.hpp"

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
    "encode and decode read standard input if the document is '-', and take\n"
    "  --out <file>     default: standard output\n"
    "  --hex            the EXI side is hexadecimal text\n"
    "  --fragment       the document is one element on its own, as signatures need it\n"
    "  --pretty         decode only: one element per line, indented\n"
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
};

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
        } else if (flags.contains(arg)) {
            out.flags.insert(arg);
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

int encode(std::span<char* const> args) {
    const auto o = parse(args, 2, {"--hex", "--fragment"});
    const bool hex = o.flags.contains("--hex");
    if (o.out.empty() && !hex && isatty(STDOUT_FILENO)) throw usage_error("EXI is binary; use --out or --hex");
    mexido::xml_codec codec(o.files[0], o.folders);
    const auto exi = codec.encode(read(o.files[1]), o.flags.contains("--fragment") ? mexido::content::fragment
                                                                                   : mexido::content::document);
    const std::string data(exi.begin(), exi.end());
    write(o.out, hex ? to_hex(data) + "\n" : data);
    return 0;
}

int decode(std::span<char* const> args) {
    const auto o = parse(args, 2, {"--hex", "--fragment", "--pretty"});
    mexido::xml_codec codec(o.files[0], o.folders);
    auto data = read(o.files[1]);
    if (o.flags.contains("--hex")) data = from_hex(data);
    const std::vector<std::uint8_t> exi(data.begin(), data.end());
    const auto what = o.flags.contains("--fragment") ? mexido::content::fragment : mexido::content::document;
    const auto layout = o.flags.contains("--pretty") ? mexido::layout::pretty : mexido::layout::compact;
    write(o.out, codec.decode(exi, what, layout) + "\n");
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
    mexido::generator::emitter emitter(config.units);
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
