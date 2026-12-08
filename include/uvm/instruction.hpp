#pragma once
#include <cstdint>
#include <vector>

namespace uvm {

enum class Opcode : std::uint8_t {
    LoadConst = 45,  // 0x2D
    ReadMem   = 36,  // 0x24
    WriteMem  = 78,  // 0x4E
    Min       = 94   // 0x5E
};

struct Instruction {
    Opcode opcode;
    std::int64_t operand = 0;
};

constexpr int kLoadConstSize = 4;
constexpr int kReadMemSize = 1;
constexpr int kWriteMemSize = 5;
constexpr int kMinSize = 2;

} // namespace uvm
