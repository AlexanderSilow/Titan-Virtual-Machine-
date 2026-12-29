#pragma once

#include "System/types.hpp"

namespace Titan {
    struct MemoryBox {
        u8  instruction;
        u8  register_;
        u16 value;
    };
}