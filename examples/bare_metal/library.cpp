// Encodes and decodes messages of tests/library on a microcontroller. Loan and Catalogue here are
// tests/library/loan.xml and item.xml; the expected bytes are EXIficient's.

#include <algorithm>
#include <array>

#include "board.hpp"
#include "library.hpp"

namespace {

using namespace library;

constexpr std::array<std::uint8_t, 11> serial{1};
constexpr std::array<std::uint8_t, 4> cover{0x00, 0x01, 0xfe, 0xff};
constexpr std::array<people::Person, 1> authors{{{.name = "A"}}};

constexpr std::array<std::uint8_t, 69> loan_exi{
    0x80, 0x40, 0x1d, 0x69, 0xbf, 0xac, 0x04, 0x82, 0xcb, 0xb4, 0x1c, 0x1e, 0xd8, 0x7f, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xc1, 0xc4, 0x01, 0x00, 0x00, 0x7f, 0xbf, 0xc0, 0x65, 0xa1, 0xd1, 0xd1,
    0xc0, 0xe8, 0xbc, 0xbd, 0x95, 0xe1, 0x85, 0xb5, 0xc1, 0xb1, 0x94, 0xb9, 0xbd, 0xc9, 0x9c, 0xbc, 0xfd, 0x84,
    0xf4, 0xc4, 0x7f, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x80, 0x8d, 0x58, 0x10};
constexpr std::array<std::uint8_t, 10> item_exi{0x80, 0x4a, 0x80, 0x06, 0xa8, 0x00, 0x68, 0x26, 0x05, 0x80};

// Static, so that the stack figures are those of the codec.
std::array<std::uint8_t, 128> out;
alignas(8) std::array<std::byte, 512> memory;
constinit mexido::arena arena(memory);
std::size_t size;
bool good;

void encode_loan() {
    const auto n = encode(Loan{.reader = {.name = "Zo\u00eb \U0001f6b2", .born = 1987},
                               .serial = {.magnitude = serial, .negative = true},
                               .renewed = true,
                               .cover = cover,
                               .link = "http://example.org/?a=1",
                               .count = 18446744073709551615u,
                               .balance = -300},
                          out);
    size = n ? *n : 0;
}

void decode_loan() {
    arena.reset();
    const auto message = decode(loan_exi, arena);
    const auto* loan = message ? std::get_if<Loan>(&*message) : nullptr;
    good = loan && loan->reader.name == "Zo\u00eb \U0001f6b2" && loan->reader.born == 1987 && loan->serial.negative &&
           std::ranges::equal(loan->serial.magnitude, serial) && loan->cover && std::ranges::equal(*loan->cover, cover) &&
           loan->count == 18446744073709551615u && loan->balance == -300;
}

void encode_item() {
    const auto n = encode_fragment(Item{.shelf = 1, .book = Book{.title = "T", .author = authors}}, out);
    size = n ? *n : 0;
}

void decode_item() {
    arena.reset();
    const auto message = decode_fragment(item_exi, arena);
    const auto* item = message ? std::get_if<Item>(&*message) : nullptr;
    good = item && item->book && item->book->author.size() == 1 && item->book->author[0].name == "A";
}

bool try_one(std::string_view name, std::span<const std::uint8_t> expected, void (*encode)(), void (*decode)()) {
    size = 0;
    good = false;
    const auto encode_stack = board::stack_used(encode);
    const bool same = std::ranges::equal(std::span(out).first(size), expected);
    const auto decode_stack = board::stack_used(decode);
    board::print(name);
    board::print(same && good ? ": ok, stack to encode " : ": WRONG, stack to encode ");
    board::print(encode_stack);
    board::print(", to decode ");
    board::print(decode_stack);
    board::print(", arena ");
    board::print(arena.used());
    board::print("\n");
    return same && good;
}

}  // namespace

int main() {
    const bool loan = try_one("Loan", loan_exi, encode_loan, decode_loan);
    const bool item = try_one("Item", item_exi, encode_item, decode_item);
    return loan && item ? 0 : 1;
}
