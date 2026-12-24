#include "board.hpp"

#include <algorithm>
#include <array>

int main();

extern "C" {
extern std::uint32_t _data_load[], _data_start[], _data_end[], _bss_start[], _bss_end[], _stack_bottom[], _stack_top[];
[[noreturn]] void reset();
[[noreturn]] void fault();
}

namespace {

int semihosting(int operation, const void* argument) {
    register int r0 asm("r0") = operation;
    register const void* r1 asm("r1") = argument;
    asm volatile("bkpt 0xab" : "+r"(r0) : "r"(r1) : "memory");
    return r0;
}

}  // namespace

using handler = void (*)();
[[gnu::section(".vectors"), gnu::used]] const std::array<handler, 16> vectors{
    reinterpret_cast<handler>(_stack_top), reset, fault, fault, fault, fault, fault, fault,
    fault, fault, fault, fault, fault, fault, fault, fault};

extern "C" void reset() {
    std::copy(_data_load, _data_load + (_data_end - _data_start), _data_start);
    std::fill(_bss_start, _bss_end, 0u);
    board::exit(main() == 0);
}

extern "C" void fault() {
    board::print("FAULT\n");
    board::exit(false);
}

/// The standard library calls this where it would otherwise throw. Its own version needs a system.
extern "C" [[noreturn]] void abort() {
    board::print("ABORT\n");
    board::exit(false);
}

namespace board {

void print(std::string_view text) {
    std::array<char, 65> buffer;
    while (!text.empty()) {
        const auto n = text.copy(buffer.data(), buffer.size() - 1);
        buffer[n] = '\0';
        semihosting(0x04, buffer.data());  // SYS_WRITE0
        text.remove_prefix(n);
    }
}

void print(std::uint32_t number) {
    std::array<char, 10> digits;
    std::size_t first = digits.size();
    do {
        digits[--first] = static_cast<char>('0' + number % 10);
        number /= 10;
    } while (number != 0);
    print({digits.data() + first, digits.size() - first});
}

void exit(bool success) {
    // SYS_EXIT; anything but ADP_Stopped_ApplicationExit counts as a failure.
    semihosting(0x18, reinterpret_cast<const void*>(success ? 0x20026 : 0x20023));
    for (;;) {}
}

[[gnu::noinline]] std::size_t stack_used(void (*function)()) {
    constexpr std::uint32_t paint = 0xdeadbeef;
    std::uint32_t* here;
    asm volatile("mov %0, sp" : "=r"(here));
    for (volatile std::uint32_t* p = _stack_bottom; p < here - 16; ++p) *p = paint;
    function();
    const volatile std::uint32_t* p = _stack_bottom;
    while (*p == paint) ++p;
    if (p == _stack_bottom) {
        print("stack overflow\n");
        exit(false);
    }
    return static_cast<std::size_t>(here - p) * sizeof(std::uint32_t);
}

}  // namespace board
