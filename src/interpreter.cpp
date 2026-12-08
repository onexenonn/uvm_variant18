#include "uvm/interpreter.hpp"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace uvm {

VirtualMachine::VirtualMachine(std::size_t memorySize) : memory_(memorySize, 0) {}

void VirtualMachine::loadProgram(const std::vector<std::uint8_t>& machineCode) {
    if (machineCode.size() > memory_.size()) {
        throw std::runtime_error("программа не помещается в память УВМ");
    }
    std::copy(machineCode.begin(), machineCode.end(), memory_.begin());
    programSize_ = machineCode.size();
    programCounter_ = 0;
}

std::int64_t VirtualMachine::readWord(std::size_t address) const {
    if (address + 3 >= memory_.size()) {
        throw std::runtime_error("выход за границы памяти при чтении слова");
    }
    std::uint64_t value = 0;
    for (int i = 3; i >= 0; --i) {
        value = (value << 8) | memory_[address + i];
    }
    return static_cast<std::int64_t>(value);
}

void VirtualMachine::writeWord(std::size_t address, std::int64_t value) {
    if (address + 3 >= memory_.size()) {
        throw std::runtime_error("выход за границы памяти при записи слова");
    }
    if (value < 0 || value > (1LL << 32) - 1) {
        throw std::runtime_error("значение памяти должно быть в диапазоне 0..4294967295");
    }
    std::uint64_t unsignedValue = static_cast<std::uint64_t>(value);
    for (int i = 0; i < 4; ++i) {
        memory_[address + i] = static_cast<std::uint8_t>((unsignedValue >> (8 * i)) & 0xFF);
    }
}

std::int64_t VirtualMachine::pop() {
    if (stack_.empty()) {
        throw std::runtime_error("попытка снять значение с пустого стека");
    }
    std::int64_t value = stack_.back();
    stack_.pop_back();
    return value;
}

void VirtualMachine::push(std::int64_t value) {
    stack_.push_back(value);
}

Instruction VirtualMachine::decodeAt(std::size_t offset) const {
    if (offset >= memory_.size()) {
        throw std::runtime_error("счётчик команд вышел за границы памяти");
    }
    std::uint64_t word = memory_[offset];
    std::uint8_t opcodeValue = static_cast<std::uint8_t>(word & 0x7F);
    Instruction instruction;

    switch (opcodeValue) {
    case static_cast<std::uint8_t>(Opcode::LoadConst): {
        if (offset + kLoadConstSize > memory_.size()) {
            throw std::runtime_error("неполная команда LOAD_CONST");
        }
        std::uint64_t encoded = 0;
        for (int i = kLoadConstSize - 1; i >= 0; --i) {
            encoded = (encoded << 8) | memory_[offset + i];
        }
        instruction.opcode = Opcode::LoadConst;
        instruction.operand = static_cast<std::int64_t>((encoded >> 7) & ((1ULL << 19) - 1));
        break;
    }
    case static_cast<std::uint8_t>(Opcode::ReadMem):
        instruction.opcode = Opcode::ReadMem;
        break;
    case static_cast<std::uint8_t>(Opcode::WriteMem): {
        if (offset + kWriteMemSize > memory_.size()) {
            throw std::runtime_error("неполная команда WRITE_MEM");
        }
        std::uint64_t encoded = 0;
        for (int i = kWriteMemSize - 1; i >= 0; --i) {
            encoded = (encoded << 8) | memory_[offset + i];
        }
        instruction.opcode = Opcode::WriteMem;
        instruction.operand = static_cast<std::int64_t>((encoded >> 7) & ((1ULL << 25) - 1));
        break;
    }
    case static_cast<std::uint8_t>(Opcode::Min): {
        if (offset + kMinSize > memory_.size()) {
            throw std::runtime_error("неполная команда MIN");
        }
        std::uint64_t encoded = 0;
        for (int i = kMinSize - 1; i >= 0; --i) {
            encoded = (encoded << 8) | memory_[offset + i];
        }
        instruction.opcode = Opcode::Min;
        instruction.operand = static_cast<std::int64_t>((encoded >> 7) & 0x1F);
        break;
    }
    default:
        throw std::runtime_error("неизвестный код операции: " + std::to_string(opcodeValue));
    }
    return instruction;
}

void VirtualMachine::run() {
    while (programCounter_ < programSize_) {
        Instruction instruction = decodeAt(programCounter_);
        switch (instruction.opcode) {
        case Opcode::LoadConst:
            push(instruction.operand);
            programCounter_ += kLoadConstSize;
            break;
        case Opcode::ReadMem: {
            std::int64_t address = pop();
            if (address < 0) throw std::runtime_error("отрицательный адрес памяти");
            push(readWord(static_cast<std::size_t>(address)));
            programCounter_ += kReadMemSize;
            break;
        }
        case Opcode::WriteMem: {
            std::int64_t value = pop();
            writeWord(static_cast<std::size_t>(instruction.operand), value);
            programCounter_ += kWriteMemSize;
            break;
        }
        case Opcode::Min: {
            std::int64_t first = pop();
            std::int64_t address = pop();
            if (address < 0) throw std::runtime_error("отрицательный адрес памяти");
            std::size_t target = static_cast<std::size_t>(address) +
                                 static_cast<std::size_t>(instruction.operand);
            std::int64_t second = readWord(target);
            writeWord(target, std::min(first, second));
            programCounter_ += kMinSize;
            break;
        }
        }
    }
}

std::string VirtualMachine::memoryDumpJson(std::size_t from, std::size_t to) const {
    if (from > to || to >= memory_.size()) {
        throw std::runtime_error("некорректный диапазон дампа памяти");
    }
    std::ostringstream out;
    out << "{\n  \"range\": [\"0x" << std::hex << from << "\", \"0x" << to << "\"],\n";
    out << "  \"words\": [\n";
    for (std::size_t address = from; address <= to; address += 4) {
        out << "    {\"address\": " << std::dec << address
            << ", \"value\": " << readWord(address) << "}";
        if (address + 4 <= to) out << ",";
        out << "\n";
    }
    out << "  ]\n}\n";
    return out.str();
}

} // namespace uvm
