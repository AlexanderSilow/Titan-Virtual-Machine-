#include "Machine.hpp"

#include <cmath>

#include "Rune/ASM/Checker/Checker.hpp"

using namespace Titan;

Machine::Machine() = default;

void Machine::openBin() {
    bin.open(TITAN_BIN, std::ios::in | std::ios::out | std::ios::binary | std::ios::trunc);

    if (!bin.is_open()) {
        throw std::runtime_error("Could not open bin.");
    }
}

void Machine::clearBin() {
    bin.clear();

    bin.seekp(0);

    for (int i{0}; i < std::pow(2, 16); i++) {
        bin << "00000000000000000000000000000000\n";
    }
}

void Machine::run() {
    tokenizer.open(RASM_DIR "/main.rasm");
    tokenizer.read();

    Rune::Checker checker{tokenizer.get(), RASM_DIR "/main.rasm"};
    checker.check();

    openBin();
    clearBin();

    assembler = tokenizer.get();
    assembler.assemble();
    assembler.write(bin);

    disassembleBin();

    cpu.run(banks);
}

void Machine::disassembleBin() {
    std::string line;

    bin.seekg(0);

    u16 index = 0;

    while (std::getline(bin, line)) {
        u32 instruction = 0;

        for (char c : line) {
            if (c == '0') {
                instruction <<= 1;
            }
            if (c == '1') {
                instruction <<= 1;
                instruction |= 1;
            }
        }

        MemoryBox box{};
        box.instruction = (instruction >> 24) & 0xFF;
        box.register_   = (instruction >> 16) & 0xFF;
        box.value       =  instruction        & 0xFFFF;

        banks[0].store(index, box);
        index++;
    }
}
