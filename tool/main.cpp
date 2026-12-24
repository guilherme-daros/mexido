// The command line tool. See `usage`.

#include <algorithm>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <print>
#include <ranges>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "config.hpp"
#include "emit.hpp"
#include "xsd.hpp"

namespace {

namespace fs = std::filesystem;
using mexido::schema::schema_error;

constexpr std::string_view usage =
    "usage: mexido generate <config> [--xsd-dir <dir>]... [--out <dir>] [--check]\n"
    "\n"
    "Writes C++ message classes for the schemas that the config file names.\n"
    "\n"
    "  --xsd-dir  where to look for schemas, besides the folder of the config file\n"
    "  --out      the folder that gets include/, src/ and grammars.txt; default: that of the config file\n"
    "  --check    write nothing; fail if a file is out of date\n";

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

int generate(std::span<char* const> args) {
    fs::path config_file, out;
    std::vector<fs::path> folders;
    bool check = false;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string_view arg = args[i];
        const auto next = [&] {
            if (++i == args.size()) throw usage_error(std::format("{} needs a value", arg));
            return fs::path(args[i]);
        };
        if (arg == "--xsd-dir") {
            folders.push_back(next());
        } else if (arg == "--out") {
            out = next();
        } else if (arg == "--check") {
            check = true;
        } else if (arg.starts_with('-') || !config_file.empty()) {
            throw usage_error(std::format("unexpected argument '{}'", arg));
        } else {
            config_file = arg;
        }
    }
    if (config_file.empty()) throw usage_error("no config file given");
    folders.insert(folders.begin(), config_file.parent_path());
    if (out.empty()) out = config_file.parent_path();

    const auto config = mexido::generator::read_config(config_file);
    mexido::generator::emitter emitter(config.units);
    for (const auto& target : config.targets) {
        mexido::schema::schema_set schemas(locate(target.file, folders), folders, config.opaque);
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
        std::ofstream file(path, std::ios::binary);
        file << text;
        if (!file.flush()) throw schema_error(std::format("cannot write {}", path.string()));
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
