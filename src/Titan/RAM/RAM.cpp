#include "RAM.hpp"

#include <cmath>
#include <memory>

using namespace Titan;

RAM::RAM() {
    clear();
}

void RAM::clear() {
    boxes.clear();

    for (int i{0}; i < std::pow(2, 16); i++) {
        boxes.push_back({0, 0, 0});
    }
}

void RAM::store(u16 address, MemoryBox new_box) {
    boxes[address] = new_box;
}

MemoryBox RAM::load(u16 address) const {
    return boxes[address];
}
