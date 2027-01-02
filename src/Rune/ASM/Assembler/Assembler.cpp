#include "Assembler.hpp"
#include "Rune/ASM/Expect/Expect.hpp"

#include "Rune/ASM/Argument.hpp"
#include "Rune/ASM/Include.hpp"

#include <bitset>
#include <iostream>

#include "Rune/ASM/Binding.hpp"

using namespace Rune;
using namespace Rune::Expect;

using namespace Titan;

void Assembler::inplace(std::fstream& bin, u16 adress, u8 instruction, u8 register_, u16 value) {
    bin.seekp(adress * 33);
    bin << std::bitset<8>  (instruction)
        << std::bitset<8>  (register_)
        << std::bitset<16> (value)
        << '\n';
}

u8 Assembler::tokenToRegister(const TokenType type) {
    switch (type) {
        case TokenType::A: return Registers::A;
        case TokenType::B: return Registers::B;
        case TokenType::C: return Registers::C;
        case TokenType::D: return Registers::D;
        case TokenType::E: return Registers::E;
        case TokenType::F: return Registers::F;
        case TokenType::R: return Registers::R;
        case TokenType::FL: return Registers::FL;
        case TokenType::MP: return Registers::MP;
        case TokenType::MM: return Registers::MM;
        case TokenType::MB: return Registers::MB;
        case TokenType::SP: return Registers::SP;
        case TokenType::PC: return Registers::PC;
        default: throwUnexpectedToken(get(), "Unexpected register");
    }
}

u8 Assembler::tokenToInstruction(const TokenType type) {
    switch (type) {
        case TokenType::Move:    return Instructions::Move;
        case TokenType::Add:     return Instructions::Add;
        case TokenType::Sub:     return Instructions::Sub;
        case TokenType::Load:    return Instructions::Load;
        case TokenType::Store:   return Instructions::Store;
        case TokenType::LoadMacro:  return Instructions::LoadMacro;
        case TokenType::StoreMacro: return Instructions::StoreMacro;
        case TokenType::Compare: return Instructions::Compare;
        case TokenType::And:     return Instructions::And;
        case TokenType::Nor:     return Instructions::Nor;
        case TokenType::Syscall: return Instructions::Syscall;
        default: throwUnexpectedToken(get(), "Unexpected instruction");
    }
}

u16 Assembler::tokenToValue(const Token &token) {
    switch (token.type) {
        case TokenType::Number:     expectValueInRange(std::stoi(token.value), token); return std::stoi(token.value);
        case TokenType::Identifier: return tokenToLabel(token);
        case TokenType::Hex:        expectValueInRange(std::stoi(token.value, nullptr, 16), token); return std::stoi(token.value, nullptr, 16);
        case TokenType::Binary:     expectValueInRange(std::stoi(token.value, nullptr, 2), token); return std::stoi(token.value, nullptr, 2);
        case TokenType::Character:  throwUndefinedBehavior("Character");
        case TokenType::String:     throwUndefinedBehavior("String");
        default: return tokenToRegister(token.type);
    }
}

u16 Assembler::tokenToLabel(const Token &token) {
    for (auto& label : labels) {
        if (label.name == token.value) {
            return label.address;
        }
    }

    throwUndefinedBehavior("Unknown label: " + token.value);
}

bool Assembler::isTokenRegister(TokenType type) {
    switch (type) {
        case TokenType::A:  return true;
        case TokenType::B:  return true;
        case TokenType::C:  return true;
        case TokenType::D:  return true;
        case TokenType::E:  return true;
        case TokenType::F:  return true;
        case TokenType::R:  return true;
        case TokenType::FL: return true;
        case TokenType::MP: return true;
        case TokenType::MM: return true;
        case TokenType::MB: return true;
        case TokenType::SP: return true;
        case TokenType::PC: return true;
        default: return false;
    }
}

Argument Assembler::tokenToArgument(const Token &token) {
    if (token.value == "%r0") return Argument::R0;
    if (token.value == "%r1") return Argument::R1;
    if (token.value == "%r2") return Argument::R2;
    if (token.value == "%r3") return Argument::R3;
    if (token.value == "%r4") return Argument::R4;
    if (token.value == "%r5") return Argument::R5;

    if (token.value == "%i0") return Argument::I0;
    if (token.value == "%i1") return Argument::I1;
    if (token.value == "%i2") return Argument::I2;
    if (token.value == "%i3") return Argument::I3;
    if (token.value == "%i4") return Argument::I4;
    if (token.value == "%i5") return Argument::I5;

    throwUnexpectedToken(token, "Unknown argument");
}

bool Assembler::isTokenArgument(TokenType type) {
    switch (type) {
        case TokenType::RegisterArg: return true;
        case TokenType::ValueArg:    return true;
        default: return false;
    }
}

bool Assembler::isArgumentRegister(Argument arg) {
    switch (arg) {
        case Argument::R0: return true;
        case Argument::R1: return true;
        case Argument::R2: return true;
        case Argument::R3: return true;
        case Argument::R4: return true;
        case Argument::R5: return true;
        default: return false;
    }
}

void Assembler::createLabel() {
    std::string name = get().value;

    Label label = {locationCounter, name};

    if (name[0] == '.') {
        std::string new_name = currentScope.name;
        new_name.append(label.name);
        label.name  = new_name;
        get().value = new_name;
    }

    if (index + 1 >= tokens.size() || tokens[index + 1].type != TokenType::Colon) return;

    advance();

    if (name[0] != '.') {
        currentScope = label;
    }

    labels.push_back(label);
}

void Assembler::createDefineLabel() {
    std::string name = get().value;
    advance();

    Label label = {tokenToValue(get()), name};

    labels.push_back(label);
}

void Assembler::setOrigin() {
    advance();
    locationCounter = tokenToValue(get());
}

void Assembler::twoOperants() {
    u8 inst = tokenToInstruction(get().type);
    advance();
    u8 reg = tokenToRegister(get().type);
    advance();
    u16 value = tokenToValue(get());
    if (isTokenRegister(get().type)) inst |= Instructions::Register;
    boxes.push_back({inst, reg, value, locationCounter});
    locationCounter++;
}

void Assembler::parseLoad() {
    u8 inst = tokenToInstruction(get().type);
    advance();
    u8 reg = tokenToRegister(get().type);
    boxes.push_back({inst, reg, 0, locationCounter});
    locationCounter++;
}

void Assembler::parseStore() {
    u8 inst = tokenToInstruction(get().type);
    advance();

    u8 reg    = 0;
    u16 value = 0;

    if (isTokenRegister(get().type)) {
        reg = tokenToRegister(get().type);
    } else {
        value = tokenToValue(get());
    }

    boxes.push_back({inst, reg, value, locationCounter});
    locationCounter++;
}

void Assembler::assembleMacro() {
    advance();
    expect(TokenType::Identifier, get());
    std::string name = get().value;
    advance();

    Macro macro = {name, {}};

    while (get().type == TokenType::RegisterArg || get().type == TokenType::ValueArg) {
        macro.arguments.push_back(tokenToArgument(get()));
        advance();
    }

    expect(TokenType::Colon, get());
    advance();

    for (; index < tokens.size(); index++) {
        if (get().type == TokenType::End) {
            macros.push_back(macro);
            return;
        }

        macro.tokens.push_back(get());
    }

    throwUndefinedBehavior("Macro does not have an end");
}

// Hur många tokens som står efter macrots namn på samma rad
size_t Assembler::argumentsOnLine() {
    size_t count = 0;

    while (index + count + 1 < tokens.size() &&
           tokens[index + count + 1].line == get().line &&
           tokens[index + count + 1].file == get().file) count++;

    return count;
}

void Assembler::assemble() {
    for (index = 0; index < tokens.size(); index++) {
        if (get().type == TokenType::Org) {
            setOrigin();
            continue;
        }
        if (get().type == TokenType::Include) {
            advance();
            expect(TokenType::String, get());

            std::string path = includePath(get().file, get().value);
            bool isFileIncluded = false;

            for (const auto& include : included) {
                if (include == path) {
                    isFileIncluded = true;
                }
            }

            Tokenizer tokenizer;

            if (!isFileIncluded) { included.push_back(path); tokenizer.open(path); }

            tokens.erase(tokens.begin() + index - 1, tokens.begin() + index + 1);

            if (!isFileIncluded) {
                tokenizer.read();

                tokens.insert(tokens.begin() + index - 1, tokenizer.get().begin(), tokenizer.get().end());
            }

            index -= 2;

            continue;
        }
        if (get().type == TokenType::Identifier) {
            bool isLabel = true;
            bool isMatched = false;

            for (auto macro : macros) {
                bool isMatch = true;
                if (macro.name == get().value) {
                    std::vector<Binding> bindings;

                    isMatched = true;

                    if (macro.arguments.size() != argumentsOnLine()) continue;

                    for (int i = 0; i < macro.arguments.size(); i++) {
                        if (isArgumentRegister(macro.arguments[i]) != isTokenRegister(tokens[index + i + 1].type)) {
                            isMatch = false;
                            break;
                        }
                        bindings.push_back({tokens[index + i + 1], macro.arguments[i]});
                    }

                    if (isMatch) {
                        for (auto& token : macro.tokens) {
                            if (token.type == TokenType::RegisterArg) {
                                for (auto& binding : bindings) {
                                    if (tokenToArgument(token) == binding.arg) {
                                        token.type  = binding.token.type;
                                        token.value = binding.token.value;
                                        break;
                                    }
                                }
                            }

                            if (token.type == TokenType::ValueArg) {
                                for (auto& binding : bindings) {
                                    if (tokenToArgument(token) == binding.arg) {
                                        token.type  = binding.token.type;
                                        token.value = binding.token.value;
                                        break;
                                    }
                                }
                            }
                        }


                        tokens.erase(tokens.begin() + index, tokens.begin() + index + 1 + macro.arguments.size());
                        tokens.insert(tokens.begin() + index, macro.tokens.begin(), macro.tokens.end());
                        index--;
                        isLabel = false;
                        break;
                    }
                }
            }

            if (isLabel && !isMatched)
                createLabel();
            else if (isLabel) {
                throwUnexpectedToken(get(), "Unknown label");
            }

            continue;
        }
        if (get().type == TokenType::Define) {
            advance();
            createDefineLabel();
            continue;
        }
        if (get().type == TokenType::Macro) {
            assembleMacro();
            continue;
        }

        TokenType t = get().type;
        if (t == TokenType::Move  || t == TokenType::Add     ||
            t == TokenType::Sub   || t == TokenType::Load    ||
            t == TokenType::Store || t == TokenType::Compare ||
            t == TokenType::LoadMacro || t == TokenType::StoreMacro ||
            t == TokenType::And   || t == TokenType::Syscall ||
            t == TokenType::Nor   ||
            t == TokenType::StoreData) locationCounter++;
    }

    locationCounter = 0;

    for (index = 0; index < tokens.size(); index++) {
        if (get().type == TokenType::Org) {
            setOrigin();
            continue;
        }

        if (get().type == TokenType::Macro) {
            while (get().type != TokenType::End) {
                advance();
            }
            continue;
        }

        if (get().type == TokenType::Move    || get().type == TokenType::Add || get().type == TokenType::Sub ||
            get().type == TokenType::Compare || get().type == TokenType::And ||
            get().type == TokenType::Nor) { twoOperants(); continue; }


        if (get().type == TokenType::Load || get().type == TokenType::LoadMacro) {
            parseLoad();
            continue;
        }
        if (get().type == TokenType::Store || get().type == TokenType::StoreMacro) {
            parseStore();
            continue;
        }

        if (get().type == TokenType::Syscall) {
            boxes.push_back({Instructions::Syscall, 0, 0, locationCounter});
            locationCounter++;
            continue;
        }

        if (get().type == TokenType::StoreData) {
            advance();
            boxes.push_back({0, 0, tokenToValue(get()), locationCounter});
            locationCounter++;
            continue;
        }

        if (get().type == TokenType::Define) {
            advance(); advance(); continue;
        }

        // En label: namnet och kolonet är redan klara från första varvet
        if (get().type == TokenType::Identifier && index + 1 < tokens.size() &&
            tokens[index + 1].type == TokenType::Colon) {
            advance(); continue;
        }

        if (get().type == TokenType::Include) {
            advance(); continue;
        }

        throwUnexpectedToken(get(), "Unknown token");
    }
}


void Assembler::write(std::fstream& bin) {
    for (auto& box : boxes) {
        inplace(bin, box.address, box.instruction, box.register_, box.value);
    }
}
