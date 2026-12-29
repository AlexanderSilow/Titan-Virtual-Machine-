#pragma once

#include "Rune/ASM/Argument.hpp"
#include "Rune/ASM/Token.hpp"

namespace Rune {
    struct Binding {
        Token token;
        Argument arg;
    };
}
