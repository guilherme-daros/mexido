// libFuzzer target; build with Clang and -DMEXIDO_FUZZ=ON.
// usage: xml_fuzz [options] <corpus folder>, with MEXIDO_SCHEMA set to a schema, "none" or "types".
// The first three bytes select XML or EXI, document or fragment, and the options of EXI.
// Without compression, the rest of the first byte selects self-contained elements (named like one of
// the document) and how types are represented.
// EXI to decompress is compressed here first: mutating it would hardly ever give valid data.

#include <cstdint>
#include <cstdlib>
#include <string_view>
#include <utility>
#include <vector>

#include "compression/deflate.hpp"
#include "xml_promises.hpp"

namespace {

/// Of the `number`th element of the document.
std::vector<mexido::xml_name> some_element(std::string_view xml, unsigned number) {
    pugi::xml_document document;
    if (!document.load_buffer(xml.data(), xml.size())) return {};
    std::vector<mexido::xml_name> all;
    const auto collect = [&](auto& self, pugi::xml_node node, int depth) -> void {
        for (const auto child : node.children()) {
            if (child.type() != pugi::node_element || depth > 300) continue;
            const auto name = expanded(child, child.name());
            const auto end = name.rfind('}');
            all.push_back({name.substr(1, end - 1), name.substr(end + 1)});
            self(self, child, depth + 1);
        }
    };
    collect(collect, document, 0);
    if (all.empty()) return {};
    return {all[number % all.size()]};
}

mexido::xml_codec make_codec() {
    const char* const schema = std::getenv("MEXIDO_SCHEMA");
    if (schema == nullptr) std::abort();
    if (schema == std::string_view("none")) return mexido::xml_codec(mexido::without_schema::nothing);
    if (schema == std::string_view("types")) return mexido::xml_codec(mexido::without_schema::xsd_types);
    return mexido::xml_codec(schema);
}

}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    static auto codec = make_codec();
    if (size < 3) return 0;
    mexido::exi_options options;
    options.strict = data[1] & 1;
    options.byte_aligned = data[1] & 2;
    if (data[0] & 4) {
        options.byte_aligned = false;
        (data[1] & 2 ? options.compression : options.pre_compression) = true;
        options.block_size = data[0] >> 3 == 0 ? 1'000'000 : data[0] >> 3;
    }
    options.comments = !options.strict && data[1] & 4;
    options.processing_instructions = !options.strict && data[1] & 8;
    options.dtd = !options.strict && data[1] & 16;
    options.prefixes = !options.strict && data[1] & 32;
    options.lexical_values = data[1] & 64;
    options.in_header = data[1] & 128;
    if (data[2] != 0) options.value_partition_capacity = data[2] < 16 ? data[2] : mexido::exi_options::unlimited;
    if (data[2] & 16) options.value_max_length = data[2] >> 5;
    options.validate = data[2] % 8 == 7;
    std::vector<std::uint8_t> input(data + 3, data + size);
    if (!(data[0] & 4)) {
        if (data[0] & 8 && !options.strict) {
            options.self_contained = true;
            options.self_contained_elements =
                some_element({reinterpret_cast<const char*>(input.data()), input.size()}, data[2] >> 3);
        }
        const std::string xs = "http://www.w3.org/2001/XMLSchema";
        constexpr const char* names[]{"string", "decimal", "double", "integer", "boolean", "dateTime", "hexBinary"};
        if (const unsigned choice = data[0] >> 4; choice != 0) {
            const auto as = [&](unsigned n) { return names[(choice + n) % 7]; };
            options.representations = {{{xs, "decimal"}, as(0)}, {{xs, "string"}, as(choice / 7)},
                                       {{xs, "double"}, as(3)}, {{xs, "integer"}, as(5)}, {{xs, "hexBinary"}, as(2)},
                                       {{xs, "date"}, as(1)}, {{xs, "boolean"}, as(4)}};
        }
    }
    try {
        codec.set_options(options);
    } catch (const mexido::schema_error&) {  // damaged XML has names that are none
        options.self_contained_elements.clear();
        codec.set_options(options);
    }
    if (options.compression && !(data[0] & 1) && !input.empty()) {
        std::vector<std::uint8_t> packed{input[0]};
        // As one stream, although it might need more: for more than 100 values in a block.
        mexido::deflate(std::span(input).subspan(1), packed);
        input = std::move(packed);
    }
    check_promises(codec, input, data[0] & 1,
                   data[0] & 2 ? mexido::content::fragment : mexido::content::document);
    return 0;
}
