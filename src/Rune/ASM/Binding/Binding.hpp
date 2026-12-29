#pragma once

#include "Rune/ASM/Argument/Argument.hpp"
#include "Rune/ASM/Token/Token.hpp"

namespace Rune {
    struct Binding {
        Token token;
        Argument arg;
    };
}
