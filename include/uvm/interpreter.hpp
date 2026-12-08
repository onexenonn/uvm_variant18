#pragma once
#include "uvm/instruction.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace uvm {

class VirtualMachine {
public:
    explicit VirtualMachine(std::size_t memorySize = 65536);

    void loadProgram(const std::vector<std::uint8_t>& machineCode);
    void run();

    std::int64_t readWord(std::size_t address) const;
    void writeWord(std::size_t address, std::int64_t value);

    const std::vector<std::uint8_t>& memory() const { return memory_; }
    std::string memoryDumpJson(std::size_t from, std::size_t to) const;

private:
    std::vector<std::uint8_t> memory_;
    std::vector<std::int64_t> stack_;
    std::size_t programSize_ = 0;
    std::size_t programCounter_ = 0;

    std::int64_t pop();
    void push(std::int64_t value);
    Instruction decodeAt(std::size_t offset) const;
};

} // namespace uvm
