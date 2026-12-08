#include "uvm/assembler.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace {

std::string readFile(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("не удалось открыть файл: " + path);
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str();
}

void writeFile(const std::string& path, const std::vector<std::uint8_t>& bytes) {
    std::ofstream output(path, std::ios::binary);
    if (!output) throw std::runtime_error("не удалось создать файл: " + path);
    output.write(reinterpret_cast<const char*>(bytes.data()),
                 static_cast<std::streamsize>(bytes.size()));
    if (!output) throw std::runtime_error("ошибка записи файла: " + path);
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 3 || argc > 4) {
        std::cerr << "Использование: uvm_assembler <исходный.json> <выходной.bin> [--test]\n";
        return 1;
    }

    try {
        const std::string sourcePath = argv[1];
        const std::string outputPath = argv[2];
        const bool testMode = argc == 4 && std::string(argv[3]) == "--test";

        const std::vector<uvm::Instruction> program =
            uvm::parseAssembly(readFile(sourcePath));
        const std::vector<std::uint8_t> machineCode = uvm::encodeProgram(program);

        if (testMode) {
            std::cout << "Промежуточное представление:\n";
            for (std::size_t i = 0; i < program.size(); ++i) {
                std::cout << i << ": " << uvm::instructionToText(program[i]) << "\n";
            }
            std::cout << "Машинный код:\n"
                      << uvm::bytesToHexString(machineCode) << "\n";
        }

        writeFile(outputPath, machineCode);
        std::cout << "Ассемблировано команд: " << program.size() << "\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << "\n";
        return 1;
    }
}
