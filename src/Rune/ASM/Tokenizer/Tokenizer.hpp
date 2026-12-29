#pragma once
#include <vector>
#include <fstream>

#include "Rune/ASM/Token/Token.hpp"

namespace Rune {
    class Tokenizer {
        std::vector<Token> tokens;

        std::fstream file;

        public:

        Tokenizer() = default;

        void open(std::string fileName);

        void read();

        void pollToken(std::string word);

        auto& get() { return tokens; }
    };
}