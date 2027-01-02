#pragma once
#include <fstream>

#include "System/types.hpp"

#include "ByteCode/Instructions/Instructions.hpp"
#include "ByteCode/Registers/Registers.hpp"
#include "Rune/ASM/Box.hpp"
#include "Rune/ASM/Label.hpp"
#include "Rune/ASM/Macro.hpp"

#include "Rune/ASM/Tokenizer/Tokenizer.hpp"

namespace Rune {
    class Assembler {
        std::vector<Token> tokens;

        std::vector<Box> boxes;

        std::vector<Label> labels;
        Label currentScope{};

        std::vector<Macro> macros;
        Macro* currentMacro{nullptr};

        u16 locationCounter = 0;
        size_t index = 0;

        std::vector<std::string> included;

        Token& get() { return tokens[index]; }

        void advance() { index++; }

        void inplace(std::fstream& bin, u16 adress, u8 instruction, u8 register_, u16 value);

        void setOrigin();

        void createLabel();
        void createDefineLabel();

        u8 tokenToInstruction (TokenType type);
        u8 tokenToRegister    (TokenType type);
        u16 tokenToValue      (const Token &token);
        u16 tokenToLabel      (const Token &token);
        bool isTokenRegister  (TokenType type);
        Argument tokenToArgument(const Token &token);
        bool isTokenArgument(TokenType type);
        bool isArgumentRegister(Argument arg);

        void twoOperants();

        void parseLoad();
        void parseStore();

        void assembleMacro();
        size_t argumentsOnLine();

        public:

        Assembler() = default;

        Assembler(const std::vector<Token> &tokens) : tokens(tokens) {}

        void assemble();
        void write(std::fstream& bin);
    };
}