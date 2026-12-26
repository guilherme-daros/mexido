// Compressed EXI on a microcontroller: reads what `mexido encode --compress` made of a catalogue,
// writes it again, and reads that.

#include <algorithm>
#include <array>

#include "board.hpp"
#include "catalogue.hpp"
#include "library.hpp"

namespace {

using namespace library;

// Static, so that the stack figures are those of the codec.
std::array<std::uint8_t, 512> out;
alignas(8) std::array<std::byte, 5120> memory;
alignas(8) std::array<std::byte, 4096> work;
constinit mexido::arena arena(memory);
constinit mexido::arena scratch(work);
std::span<const std::uint8_t> input = catalogue_exi;
Catalogue catalogue;
std::size_t size;
bool good;

void decode_catalogue() {
    const auto message = decode(input, arena);
    const auto* found = message ? std::get_if<Catalogue>(&*message) : nullptr;
    good = found && found->item.size() == catalogue_size &&
           std::ranges::all_of(found->item, [](const Item& i) { return i.book && i.book->title == "The same title"; });
    if (good) catalogue = *found;
}

/// The smallest arena, in steps of 64 bytes, that is enough to decode.
std::size_t memory_needed() {
    for (std::size_t n = 64; n < memory.size(); n += 64) {
        mexido::arena less(std::span<std::byte>(memory).first(n));
        if (decode(input, less)) return n;
    }
    return memory.size();
}

void encode_catalogue() {
    const auto n = encode(catalogue, out, scratch);
    size = n ? *n : 0;
}

}  // namespace

int main() {
    const auto decode_stack = board::stack_used(decode_catalogue);
    if (!good) board::print("WRONG after decoding\n");
    if (!good) return 1;
    const auto encode_stack = board::stack_used(encode_catalogue);
    // The message stays where it is. It must also come back from what was just written.
    static std::array<std::uint8_t, 512> first;
    const auto first_size = size;
    std::ranges::copy(out, first.begin());
    input = std::span(first).first(first_size);
    good = false;
    arena.reset();
    decode_catalogue();
    if (good) encode_catalogue();
    good = good && size > 0 && size == first_size && std::ranges::equal(first, out);
    input = catalogue_exi;
    const auto needed = memory_needed();
    board::print(good ? "Catalogue: ok, " : "Catalogue: WRONG, ");
    board::print(catalogue_exi.size());
    board::print(" bytes read, ");
    board::print(first_size);
    board::print(" written, ");
    board::print(catalogue_plain);
    board::print(" without compression; stack to encode ");
    board::print(encode_stack);
    board::print(", to decode ");
    board::print(decode_stack);
    board::print(", arena needed ");
    board::print(needed);
    board::print("\n");
    return good ? 0 : 1;
}
