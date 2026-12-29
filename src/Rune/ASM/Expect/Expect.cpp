#include "Expect.hpp"
#include <stdexcept>

using namespace Rune;

void Expect::expect(TokenType type, Token token) {
    if (token.type  != type)
        throw std::runtime_error("Unexpected token type: "  + token.value + " Got: " + token.value);
}

void Expect::expect(const std::string& name, Token token) {
    if (token.value != name)
        throw std::runtime_error("Unexpected token value: " + token.value + " Expected: " + name);
}

void Expect::expectValueInRange(int value, Token token) {
    if (value < 0 || value > 0xFFFF)
        throw std::runtime_error("Number out of bounds: " + token.value);
}

void Expect::throwUnexpectedToken(const Token &token, const std::string &message) {
    throw std::runtime_error(message + ": " + token.value);
}

void Expect::throwUndefinedBehavior(const std::string &message) {
    throw std::runtime_error(message);
}
