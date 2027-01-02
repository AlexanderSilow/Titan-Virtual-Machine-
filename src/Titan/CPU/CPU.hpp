#pragma once

#include "System/types.hpp"
#include "Titan/RAM/RAM.hpp"
#include "Titan/Window/Window.hpp"


namespace Titan {
    class CPU {
        public:

        u16 A = 0;
        u16 B = 0;
        u16 C = 0;
        u16 D = 0;
        u16 E = 0;
        u16 F = 0;

        u16 R = 0;

        u16 FL = 0;
        u16 MP = 0;
        u16 MM = 0;
        u16 MB = 0;
        u16 SP = 0;
        u16 PC = 0;

        Window window;

        void run(std::vector<RAM>& banks);

        void setRegisterValue(RAM& ram, u16 value);
        [[nodiscard]] u16 getRegisterFromByte(u8 register_) const;
    };
}
