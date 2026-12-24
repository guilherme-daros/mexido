#include "v2g/exi/codec.hpp"
#include "v2g/iso20/common_messages.hpp"
#include "v2g/sap.hpp"

using namespace v2g;

std::size_t round_trip(std::span<const std::uint8_t> in, std::span<std::byte> memory,
                       std::span<std::uint8_t> out);

std::size_t round_trip(std::span<const std::uint8_t> in, std::span<std::byte> memory,
                       std::span<std::uint8_t> out) {
    exi::arena arena(memory);
    const auto message = exi::decode<iso20::common::schema>(in, arena);
    if (!message) return 0;
    if (const auto* req = std::get_if<iso20::common::SessionSetupReq>(&*message)) {
        return exi::encode<iso20::common::schema>(*req, out).value_or(0);
    }
    return 0;
}
