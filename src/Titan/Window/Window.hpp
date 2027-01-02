#pragma once

#include <string>
#include <vector>

#include "System/types.hpp"
#include "Titan/RAM/RAM.hpp"

namespace Titan {
    // Skärmen: 320x180 pixlar utan ram och namn. Det är samma form som en vanlig skärm (16:9).
    class Window {
        public:

        static constexpr int WIDTH  = 320;
        static constexpr int HEIGHT = 180;

        private:

        void* handle = nullptr;     // datorns eget fönster
        u64 nextFrame = 0;

        bool keys[256] = {};
        std::u16string typed;

        std::vector<u32> pixels = std::vector<u32>(WIDTH * HEIGHT);

        void show();
        void readEvents();
        void waitForFrame();

        public:

        Window() = default;
        ~Window();

        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;

        void open();
        void close();

        // false när någon har stängt fönstret (Alt+F4)
        [[nodiscard]] bool isOpen() const { return handle != nullptr; }

        // Visar bilden, läser tangenterna och väntar till nästa bild (60 per sekund).
        // Värdet i varje box är en färg: 5 bitar röd, 6 grön, 5 blå.
        // Pixel x, y ligger på y * WIDTH + x.
        void draw(const RAM& screen);

        // Är tangenten nere just nu? 'A'-'Z', '0'-'9' eller en av Key
        [[nodiscard]] bool isDown(u16 key) const { return key < 256 && keys[key]; }

        // Nästa bokstav som skrevs, 0 om det inte finns någon
        u16 nextChar();
    };

    namespace Key {
        enum : u8 {
            Backspace = 8,
            Tab       = 9,
            Enter     = 13,
            Shift     = 16,
            Control   = 17,
            Escape    = 27,
            Space     = 32,
            Left      = 37,
            Up        = 38,
            Right     = 39,
            Down      = 40,
        };
    }
}
