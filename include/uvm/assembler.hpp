#pragma once
#include "uvm/instruction.hpp"
#include <string>
#include <vector>

namespace uvm {

std::vector<Instruction> parseAssembly(const std::string& jsonText);
std::vector<std::uint8_t> encodeProgram(const std::vector<Instruction>& program);
std::string instructionToText(const Instruction& instruction);
std::string bytesToHexString(const std::vector<std::uint8_t>& bytes);

} // namespace uvm
