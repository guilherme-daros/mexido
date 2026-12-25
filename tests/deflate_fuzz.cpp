// libFuzzer target; build with Clang and -DMEXIDO_FUZZ=ON.
// Any input must survive compression, and must not break decompression.

#include <algorithm>
#include <cstdlib>

#include "compression/deflate.hpp"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    const std::span in(data, size);
    std::vector<std::uint8_t> packed, back;
    mexido::deflate(in, packed);
    if (mexido::inflate(packed, back, size) != packed.size() || !std::ranges::equal(back, in)) std::abort();
    back.clear();
    const auto used = mexido::inflate(in, back, 1 << 20);
    if (used && *used > size) std::abort();
    if (back.size() > 1 << 20) std::abort();
    return 0;
}
