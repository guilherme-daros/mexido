// libFuzzer target; build with Clang and -DMEXIDO_FUZZ=ON.
// usage: xml_fuzz [options] <corpus folder>, with MEXIDO_SCHEMA set to a schema, "none" or "types".
// The first three bytes select XML or EXI, document or fragment, and the options of EXI.

#include <cstdint>
#include <cstdlib>
#include <string_view>

#include "xml_promises.hpp"

namespace {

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
    options.comments = !options.strict && data[1] & 4;
    options.processing_instructions = !options.strict && data[1] & 8;
    options.dtd = !options.strict && data[1] & 16;
    options.prefixes = !options.strict && data[1] & 32;
    options.lexical_values = data[1] & 64;
    options.in_header = data[1] & 128;
    if (data[2] != 0) options.value_partition_capacity = data[2] < 16 ? data[2] : mexido::exi_options::unlimited;
    if (data[2] & 16) options.value_max_length = data[2] >> 5;
    codec.set_options(options);
    check_promises(codec, {data + 3, size - 3}, data[0] & 1,
                   data[0] & 2 ? mexido::content::fragment : mexido::content::document);
    return 0;
}
