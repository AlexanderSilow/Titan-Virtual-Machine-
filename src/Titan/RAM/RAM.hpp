#pragma once

#include <vector>

#include "System/types.hpp"
#include "Titan/MemoryBox/MemoryBox.hpp"

namespace Titan {
    class RAM {
        std::vector<MemoryBox> boxes;

        public:

        RAM();

        void store(u16 address, MemoryBox new_box);
        [[nodiscard]] MemoryBox load(u16 address) const;

        void clear();

        auto& get() { return boxes; }
    };
}