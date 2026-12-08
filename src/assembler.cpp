#include "uvm/assembler.hpp"
#include "uvm/json.hpp"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <unordered_map>

namespace uvm {
namespace {

const std::unordered_map<std::string, Opcode> kOpcodeNames = {
    {"LOAD_CONST", Opcode::LoadConst},
    {"READ_MEM", Opcode::ReadMem},
    {"WRITE_MEM", Opcode::WriteMem},
    {"MIN", Opcode::Min}
};

std::string opcodeName(Opcode opcode) {
    switch (opcode) {
    case Opcode::LoadConst: return "LOAD_CONST";
    case Opcode::ReadMem: return "READ_MEM";
    case Opcode::WriteMem: return "WRITE_MEM";
    case Opcode::Min: return "MIN";
    }
    return "UNKNOWN";
}

void appendUnsigned(std::vector<std::uint8_t>& bytes, std::uint64_t value, std::size_t size) {
    for (std::size_t i = 0; i < size; ++i) {
        bytes.push_back(static_cast<std::uint8_t>((value >> (8 * i)) & 0xFF));
    }
}

} // namespace

std::vector<Instruction> parseAssembly(const std::string& jsonText) {
    JsonValue root = parseJson(jsonText);
    if (!root.isArray()) {
        throw std::runtime_error("корнем языка ассемблера должен быть JSON-массив команд");
    }

    std::vector<Instruction> program;
    for (const JsonValue& item : root.array) {
        if (!item.isObject()) {
            throw std::runtime_error("каждая команда должна быть JSON-объектом");
        }
        const JsonValue* opcodeValue = item.find("op");
        if (opcodeValue == nullptr || !opcodeValue->isString()) {
            throw std::runtime_error("в команде отсутствует строковое поле \"op\"");
        }

        auto opcodeIt = kOpcodeNames.find(opcodeValue->string);
        if (opcodeIt == kOpcodeNames.end()) {
            throw std::runtime_error("неизвестная команда: " + opcodeValue->string);
        }

        Instruction instruction;
        instruction.opcode = opcodeIt->second;

        const JsonValue* argument = item.find("arg");
        if (instruction.opcode != Opcode::ReadMem) {
            if (argument == nullptr) {
                throw std::runtime_error("команда " + opcodeName(instruction.opcode) + " требует поле \"arg\"");
            }
            instruction.operand = argument->asInt();
        } else if (argument != nullptr) {
            throw std::runtime_error("команда READ_MEM не принимает операнд");
        }

        switch (instruction.opcode) {
        case Opcode::LoadConst:
            if (instruction.operand < 0 || instruction.operand > (1LL << 19) - 1) {
                throw std::runtime_error("константа LOAD_CONST должна быть в диапазоне 0..524287");
            }
            break;
        case Opcode::WriteMem:
            if (instruction.operand < 0 || instruction.operand > (1LL << 25) - 1) {
                throw std::runtime_error("адрес WRITE_MEM должен быть в диапазоне 0..33554431");
            }
            break;
        case Opcode::Min:
            if (instruction.operand < 0 || instruction.operand > 31) {
                throw std::runtime_error("смещение MIN должно быть в диапазоне 0..31");
            }
            break;
        default:
            break;
        }

        program.push_back(instruction);
    }
    return program;
}

std::vector<std::uint8_t> encodeProgram(const std::vector<Instruction>& program) {
    std::vector<std::uint8_t> bytes;
    for (const Instruction& instruction : program) {
        switch (instruction.opcode) {
        case Opcode::LoadConst:
            appendUnsigned(bytes, static_cast<std::uint64_t>(Opcode::LoadConst) |
                                      (static_cast<std::uint64_t>(instruction.operand) << 7),
                           kLoadConstSize);
            break;
        case Opcode::ReadMem:
            appendUnsigned(bytes, static_cast<std::uint64_t>(Opcode::ReadMem), kReadMemSize);
            break;
        case Opcode::WriteMem:
            appendUnsigned(bytes, static_cast<std::uint64_t>(Opcode::WriteMem) |
                                      (static_cast<std::uint64_t>(instruction.operand) << 7),
                           kWriteMemSize);
            break;
        case Opcode::Min:
            appendUnsigned(bytes, static_cast<std::uint64_t>(Opcode::Min) |
                                      (static_cast<std::uint64_t>(instruction.operand) << 7),
                           kMinSize);
            break;
        }
    }
    return bytes;
}

std::string instructionToText(const Instruction& instruction) {
    std::ostringstream out;
    out << opcodeName(instruction.opcode);
    if (instruction.opcode != Opcode::ReadMem) {
        out << " " << instruction.operand;
    }
    return out.str();
}

std::string bytesToHexString(const std::vector<std::uint8_t>& bytes) {
    std::ostringstream out;
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        if (i != 0) out << ", ";
        out << "0x" << std::hex << std::uppercase << std::setw(2) << std::setfill('0')
            << static_cast<int>(bytes[i]);
    }
    return out.str();
}

} // namespace uvm
