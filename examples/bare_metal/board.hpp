#pragma once

// The least that a program without operating system needs. Output goes to the debugger or
// emulator through ARM semihosting.

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace board {

void print(std::string_view text);
void print(std::uint32_t number);
[[noreturn]] void exit(bool success);

/// The most stack that `function` uses, in bytes.
std::size_t stack_used(void (*function)());

}  // namespace board
