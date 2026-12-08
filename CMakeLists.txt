cmake_minimum_required(VERSION 3.16)
project(uvm_variant18 CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(uvm_core
    src/json.cpp
    src/assembler.cpp
    src/interpreter.cpp
)
target_include_directories(uvm_core PUBLIC include)

add_executable(uvm_assembler src/assembler_main.cpp)
target_link_libraries(uvm_assembler PRIVATE uvm_core)

add_executable(uvm_interpreter src/interpreter_main.cpp)
target_link_libraries(uvm_interpreter PRIVATE uvm_core)
