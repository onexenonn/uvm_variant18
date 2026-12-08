#!/usr/bin/env bash
set -euo pipefail

cmake -S . -B build
cmake --build build

./build/uvm_assembler tests/load_const.json /tmp/load.bin --test
./build/uvm_assembler tests/read_mem.json /tmp/read.bin --test
./build/uvm_assembler tests/write_mem.json /tmp/write.bin --test
./build/uvm_assembler tests/min.json /tmp/min.bin --test

./build/uvm_assembler tests/min_vector_task.json /tmp/task.bin
./build/uvm_interpreter /tmp/task.bin /tmp/task_dump.json 96 207
