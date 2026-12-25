// DEFLATE. The compressed data comes from zlib, by way of Python.

#include <algorithm>
#include <cstdint>
#include <random>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

#include "check.hpp"
#include "compression/deflate.hpp"

namespace {

using bytes = std::vector<std::uint8_t>;

bytes unpacked(const char* hex) {
    const auto in = from_hex(hex);
    bytes out;
    return mexido::inflate(in, out, 1 << 20) == in.size() ? out : bytes{'?'};
}

/// Returns the size of the compressed data.
std::size_t check(const bytes& data) {
    bytes packed, back;
    mexido::deflate(data, packed);
    CHECK(mexido::inflate(packed, back, data.size()) == packed.size());
    CHECK(back == data);
    if (!data.empty()) {
        back.clear();
        CHECK(!mexido::inflate(packed, back, data.size() - 1));
        CHECK(!mexido::inflate(std::span(packed).first(packed.size() - 1), back, data.size()));
    }
    return packed.size();
}

}  // namespace

int main() {
    // Stored, with fixed codes, and with codes of its own.
    const std::string_view text = "exi exi exi";
    const bytes expected(text.begin(), text.end());
    CHECK(unpacked("010b00f4ff6578692065786920657869") == expected);
    CHECK(unpacked("4badc85448856000") == expected);
    bytes uneven;
    for (std::uint32_t i = 0, x = 1; i < 400; ++i) {
        x = (x * 1103515245 + 12345) & 0x7fffffff;
        uneven.push_back(static_cast<std::uint8_t>((x >> 16 & 15) & (x >> 21 & 15)));
    }
    CHECK(unpacked("1d904182c530084251312569a6f73feec771536a083eb31275de2cacfea4203abe4c64252548d696618d08461e8458ca9b10b5b1d2ae7379e8da719e0ca06ed84fdcbcb63823099e4e60724467d1bdb061d9e988c6546c03000b8ad8163d43ef71ca729c22c7b48c84289f152a868a6675532f2f9c90b2815f82ed5985b703a612c866af0bee4266d1430e54f069def04661d2f62318292aca184fcd34aff2782dbe4627fe2c7dcbf8cee5eaf955cfe7bffc0c128963ad594a58916c3f1d396bd9e8b1e6c43b7778320fa70b357e") == uneven);

    CHECK(check({}) <= 2);
    CHECK(check(expected) < expected.size());
    CHECK(check(bytes(100'000, 7)) < 200);
    std::mt19937 random(1);
    bytes noise(150'000);
    for (auto& b : noise) b = static_cast<std::uint8_t>(random());
    CHECK(check(noise) < noise.size() + 100);
    bytes repeated;  // almost as far apart as it can be
    for (std::size_t i = 0; i < 60'000; ++i) repeated.push_back(noise[i % 30'000]);
    CHECK(check(repeated) < 31'000);
    // Frequencies like these give the longest codes.
    bytes deep;
    for (std::uint32_t a = 1, b = 1, symbol = 0; symbol < 22; ++symbol, a = std::exchange(b, a + b)) deep.insert(deep.end(), a, static_cast<std::uint8_t>(symbol));
    std::ranges::shuffle(deep, random);
    check(deep);
    for (std::size_t size = 1; size < 300; ++size) {
        bytes data(size);
        for (auto& b : data) b = static_cast<std::uint8_t>(random() % (size % 7 + 1));
        check(data);
    }
    return failures != 0;
}
