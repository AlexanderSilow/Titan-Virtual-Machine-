#pragma once
#include <string>

#include "System/types.hpp"

namespace Rune {
    struct Box {
        u8 instruction;
        u8 register_;
        u16 value;

        u16 address;
    };
}
