#include <iostream>

#include "Titan/Machine/Machine.hpp"

int main() {
    Titan::Machine computer{};

    try {
        computer.openBin();
        computer.disassembleBin();
        computer.run();
    } catch (std::runtime_error& e) {
        std::cerr << e.what() << std::endl;
    }

    return 0;
}