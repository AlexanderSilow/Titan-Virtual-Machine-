#pragma once
#include "System/types.hpp"

namespace Titan::Instructions {
    enum Instruction : u8 {
        Move        = 1,
        MoveReg     = Move | 0b10000000,
        Add         = 3,
        AddReg      = Add | 0b10000000,
        Sub         = 5,
        SubReg      = Sub | 0b10000000,
        Load        = 7,
        Store       = 8,
        Compare     = 9,
        CompareReg  = Compare | 0b10000000,
        And         = 11,
        AndReg      = And | 0b10000000,
        Syscall     = 13,
        LoadMacro   = 14,
        StoreMacro  = 15,
        Nor         = 16,
        NorReg      = Nor | 0b10000000,

        Register    = 0b10000000,
    };
}
