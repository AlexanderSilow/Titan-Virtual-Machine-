#include "Window.hpp"

#include <chrono>
#include <thread>

// Det som är likadant på alla datorer.
// Resten finns i WindowWindows.cpp och WindowLinux.cpp.
using namespace Titan;

static u64 now() {
    auto time = std::chrono::steady_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::microseconds>(time).count();
}

// 16 bitar rrrrrggggggbbbbb blir 0xRRGGBB
static u32 toColor(u16 value) {
    u32 red   = (value >> 11) & 31;
    u32 green = (value >> 5)  & 63;
    u32 blue  =  value        & 31;

    red   = red   * 255 / 31;
    green = green * 255 / 63;
    blue  = blue  * 255 / 31;

    return (red << 16) | (green << 8) | blue;
}

Window::~Window() {
    close();
}

void Window::draw(const RAM& screen) {
    if (!isOpen()) return;

    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        pixels[i] = toColor(screen.load(i).value);
    }

    show();
    readEvents();
    waitForFrame();
}

void Window::waitForFrame() {
    nextFrame += 1000000 / 60;

    u64 time = now();
    if (nextFrame > time) std::this_thread::sleep_for(std::chrono::microseconds(nextFrame - time));
    else nextFrame = time;      // vi är sena, försök inte hinna ikapp
}

u16 Window::nextChar() {
    if (typed.empty()) return 0;

    u16 character = typed.front();
    typed.erase(0, 1);
    return character;
}
