#pragma once
#include "Rune/ASM/Token/Token.hpp"

namespace Rune {
    namespace Expect {
        void expect(TokenType type,          Token token);
        void expect(const std::string& name, Token token);

        void expectValueInRange (int value, Token token);

        [[noreturn]] void throwUnexpectedToken(const Token &token, const std::string &message);
        [[noreturn]] void throwUndefinedBehavior(const std::string &message);
    };
}