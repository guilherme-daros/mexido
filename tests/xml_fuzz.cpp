// libFuzzer target; build with Clang and -DMEXIDO_FUZZ=ON.
// usage: xml_fuzz [options] <corpus folder>, with MEXIDO_SCHEMA set to tests/library/library.xsd.
// The first byte selects XML or EXI, and document or fragment.

#include <cstdint>
#include <cstdlib>

#include "xml_promises.hpp"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    static const char* schema = std::getenv("MEXIDO_SCHEMA");
    if (schema == nullptr) std::abort();
    static mexido::xml_codec codec(schema);
    if (size == 0) return 0;
    check_promises(codec, {data + 1, size - 1}, data[0] & 1,
                   data[0] & 2 ? mexido::content::fragment : mexido::content::document);
    return 0;
}
