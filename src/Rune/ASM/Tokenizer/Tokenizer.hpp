#pragma once
#include <vector>
#include <fstream>

#include "Rune/ASM/Token.hpp"

namespace Rune {
    class Tokenizer {
        std::vector<Token> tokens;

        std::fstream file;
        std::string name;

        int line   = 0;
        int column = 0;

        public:

        Tokenizer() = default;

        void open(std::string fileName);

        void read();

        void pollToken(std::string word);

        auto& get() { return tokens; }
    };
}