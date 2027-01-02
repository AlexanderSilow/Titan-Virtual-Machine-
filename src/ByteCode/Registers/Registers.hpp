#pragma once
#include "System/types.hpp"

namespace Titan::Registers {
    enum Register {
        A  = 1,
        B  = 2,
        C  = 3,
        D  = 4,
        E  = 5,
        F  = 6,

        R  = 7,

        FL = 8,
        MP = 9,
        SP = 10,
        PC = 11,
        MM = 12,
        MB = 13,
    };
}