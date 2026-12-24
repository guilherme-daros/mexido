// Replays a recorded ISO 15118-20 charging session on a microcontroller: every message is decoded
// and encoded again, and must give the same bytes.

#include <algorithm>
#include <array>
#include <type_traits>
#include <variant>

#include "board.hpp"
#include "session.hpp"  // written by run.sh: constexpr std::array<recorded, N> session
#include "v2g/iso20/common_messages.hpp"
#include "v2g/iso20/dc.hpp"
#include "v2g/sap.hpp"

namespace {

using namespace v2g;

// Static, so that the stack figures are those of the codec.
alignas(8) constinit std::array<std::byte, 4096> memory;
constinit mexido::arena arena(memory);
constinit std::array<std::uint8_t, 2560> in, out;
std::size_t in_size, out_size;
std::variant<sap::schema::message, iso20::common::schema::message, iso20::dc::schema::message> current;
bool good;

template <class Schema>
void decode_one() {
    const std::span bytes = std::span(in).first(in_size);
    arena.reset();
    const auto keep = [](auto&& message) {
        good = message.has_value();
        if (good) current.emplace<typename Schema::message>(*message);
    };
    if constexpr (std::is_same_v<Schema, sap::schema>) {
        keep(sap::decode(bytes, arena));
    } else if constexpr (std::is_same_v<Schema, iso20::dc::schema>) {
        keep(iso20::dc::decode(bytes, arena));
    } else {
        keep(iso20::common::decode(bytes, arena));
    }
}

void encode_one() {
    std::visit([](const auto& schema) { std::visit([](const auto& message) {
        const auto size = encode(message, out);
        out_size = size ? *size : 0;
    }, schema); }, current);
}

}  // namespace

int main() {
    std::size_t decode_stack = 0, encode_stack = 0, most_memory = 0;
    int wrong = 0;
    for (const auto& r : session) {
        in_size = r.exi.size();
        std::ranges::copy(r.exi, in.begin());
        good = false;
        out_size = 0;
        decode_stack = std::max(decode_stack, board::stack_used(r.kind == 's'   ? decode_one<sap::schema>
                                                                : r.kind == 'd' ? decode_one<iso20::dc::schema>
                                                                                : decode_one<iso20::common::schema>));
        most_memory = std::max(most_memory, arena.used());
        if (good) encode_stack = std::max(encode_stack, board::stack_used(encode_one));
        wrong += !good || !std::ranges::equal(std::span(out).first(out_size), r.exi);
    }
    board::print(session.size());
    board::print(" messages, ");
    board::print(static_cast<std::uint32_t>(wrong));
    board::print(" wrong. Most used: stack to encode ");
    board::print(encode_stack);
    board::print(", to decode ");
    board::print(decode_stack);
    board::print(", arena ");
    board::print(most_memory);
    board::print("\n");
    return wrong == 0 ? 0 : 1;
}
