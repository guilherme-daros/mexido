// Message classes generated from tests/library, which uses every supported XSD construct.
// The expected bytes come from EXIficient; see exificient/encode.sh.
// usage: library_test <exificient.tsv>

#include <array>
#include <fstream>
#include <map>
#include <string>
#include <variant>
#include <vector>

#include "check.hpp"
#include "library.hpp"
#include "library_grammar.hpp"
#include "mexido/json/write.hpp"

using namespace library;

namespace {

std::map<std::string, std::string> expected;
std::array<std::byte, 1 << 14> storage;

/// The documents, as library/*.xml has them.
constexpr std::array<std::uint8_t, 11> big{1};
constexpr std::array<std::uint8_t, 4> cover{0x00, 0x01, 0xfe, 0xff};
const Loan loan{.reader = {.name = "Zoë 🚲", .born = 1987},
                .serial = {.magnitude = big, .negative = true},
                .renewed = true,
                .cover = cover,
                .link = "http://example.org/?a=1",
                .count = 18446744073709551615u,
                .balance = -300};
const Loan loan_short{.reader = {.name = "A"}, .balance = 7};

constexpr std::array<people::Person, 3> authors{{{.name = "A"}, {.name = "B"}, {.name = "C", .born = 1000}}};
constexpr std::array<std::string_view, 2> sides{"a", "b"};
const std::array<Item, 3> items{{
    {.added = -5,
     .shelf = -3,
     .book = Book{.title = "EXI", .author = authors, .pages = 300},
     .condition = Condition::_2nd_hand,
     .barcode = {{0x00, 0xff, 0x10, 0xab}},
     .price = Price{.currency = "EUR", .value = -1250}},
    {.shelf = 12, .tape = Tape{.title = "Side by side", .side = sides}, .condition = Condition::new_},
    {.tape = Tape{.title = "x", .minutes = 90}, .condition = Condition::well_read, .price = Price{}},
}};
const Item item{.shelf = 1, .book = Book{.title = "T", .author = std::span(authors).first(1)}};

template <class Schema>
void check(const std::string& file, const auto& message, auto encode, auto decode) {
    std::array<std::uint8_t, 512> buffer;
    const auto size = encode(message, std::span<std::uint8_t>(buffer));
    CHECK(size.has_value());
    if (!size) return;
    const auto bytes = std::span(buffer).first(*size);
    if (to_hex(bytes) != expected[file]) {
        ++failures;
        std::printf("%s\n  mexido     %s\n  exificient %s\n", file.c_str(), to_hex(bytes).c_str(),
                    expected[file].c_str());
    }
    mexido::arena arena(storage);
    const auto back = decode(from_hex(expected[file]), arena);
    CHECK(back.has_value());
    if (back) CHECK(mexido::to_json<Schema>(*back) == mexido::to_json<Schema>(typename Schema::message(message)));
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    std::ifstream in(argv[1]);
    for (std::string file, hex; std::getline(in, file, '\t') && std::getline(in, hex);) expected[file] = hex;
    CHECK(expected.size() == 5);

    const auto encode_document = [](const auto& m, auto out) { return encode(m, out); };
    const auto encode_element = [](const auto& m, auto out) { return encode_fragment(m, out); };
    check<schema>("loan.xml", loan, encode_document, decode);
    check<schema>("loan_short.xml", loan_short, encode_document, decode);
    check<schema>("catalogue.xml", Catalogue{items}, encode_document, decode);
    check<schema>("catalogue_empty.xml", Catalogue{}, encode_document, decode);
    check<fragment>("item.xml", item, encode_element, decode_fragment);
    return failures == 0 ? 0 : 1;
}
