#pragma once
#include <vector>

#include "Rune/ASM/Argument/Argument.hpp"
#include "Rune/ASM/Token/Token.hpp"

namespace Rune {
    struct Macro {
        std::string name;
        std::vector<Token> tokens;
        std::vector<Argument> arguments;
    };
}