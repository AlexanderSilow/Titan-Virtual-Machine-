#pragma once
#include <fstream>
#include <iostream>

#include "Rune/ASM/Assembler/Assembler.hpp"
#include "System/types.hpp"

#include "Titan/CPU/CPU.hpp"
#include "Titan/RAM/RAM.hpp"

#include "Rune/ASM/Tokenizer/Tokenizer.hpp"

namespace Titan {
    class Machine {
        CPU cpu{};
        std::vector<RAM> banks = std::vector<RAM>(2048);

        Rune::Tokenizer tokenizer{};

        Rune::Assembler assembler{};

        std::fstream bin{};

        public:

        Machine();

        void openBin        ();
        void clearBin       ();
        void disassembleBin ();

        void run();
    };
}