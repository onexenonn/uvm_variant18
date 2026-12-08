#include "uvm/interpreter.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::vector<std::uint8_t> readBinary(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("не удалось открыть файл: " + path);
    return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(input)),
                                     std::istreambuf_iterator<char>());
}

void writeText(const std::string& path, const std::string& text) {
    std::ofstream output(path);
    if (!output) throw std::runtime_error("не удалось создать файл: " + path);
    output << text;
    if (!output) throw std::runtime_error("ошибка записи файла: " + path);
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 5) {
        std::cerr << "Использование: uvm_interpreter <программа.bin> <дамп.json> <начальный_адрес> <конечный_адрес>\n";
        return 1;
    }

    try {
        const std::string programPath = argv[1];
        const std::string dumpPath = argv[2];
        const std::size_t from = std::stoull(argv[3]);
        const std::size_t to = std::stoull(argv[4]);

        uvm::VirtualMachine vm;
        vm.loadProgram(readBinary(programPath));
        vm.run();

        const std::string dump = vm.memoryDumpJson(from, to);
        writeText(dumpPath, dump);
        std::cout << dump;
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << "\n";
        return 1;
    }
}
