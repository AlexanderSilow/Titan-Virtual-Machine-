#pragma once
#include <string>
#include <utility>
#include <vector>

#include "Rune/ASM/Token.hpp"

namespace Rune {
    // Ligger mellan Tokenizer och Assembler.
    // Ändrar ingenting, letar bara efter fel och visar alla på en gång.
    class Checker {
        // Något som händer med ett namn: det skapas, används, eller så är det ett macro som körs
        enum class NameType { Label, Define, Use, UseAbove, Call };

        struct Name {
            NameType type;
            Token token;
            int macro;      // vilket macro som körs, bara för Call
        };

        struct MacroInfo {
            Token name;
            std::vector<Token> arguments;
            size_t position;            // var i tokens som @macro står
            std::vector<Name> names;    // alla namn inuti macrot
        };

        struct KnownName {
            std::string name;
            Token token;    // där det skapades
        };

        struct Error {
            Token token;
            std::string message;
        };

        std::vector<Token> tokens;
        std::string fileName;
        size_t index = 0;

        std::vector<MacroInfo> macros;
        int currentMacro = -1;          // -1 = inte inuti ett macro

        std::vector<Name> names;        // alla namn utanför macros
        std::vector<KnownName> known;   // alla labels och defines som finns
        std::string scope;

        std::vector<Error> errors;
        std::vector<std::string> files; // alla filer som är med, main.rasm först

        void error(const Token& token, const std::string& message);
        bool hasNext();
        bool nextIsColon();
        void skipLine();
        void addName(NameType type, const Token& token, int macro = -1);

        bool isRegister(const Token& token);
        bool isInstruction(const Token& token);
        bool isOperand(const Token& token);
        bool isKnown(const std::string& name);
        bool isMacro(const std::string& name);
        std::string suggestion(const std::string& word, const std::vector<std::string>& words);
        std::string describe(const MacroInfo& macro);

        std::string folder();
        std::string place(const Token& made, const Token& now);
        void readIncludes();

        void findMacros();
        void compareMacros();

        void checkStatement();
        void checkLabel();
        void checkMacro();
        void checkDefine();
        void checkInstruction();
        void checkCall();
        void checkUnknownWord();
        bool checkRegister(const Token& token, const std::string& owner);
        bool checkValue(const Token& token, const std::string& owner, bool above = false);
        bool checkArgument(const Token& token);
        void checkNothingLeft(const std::string& owner);

        bool checkLoop(int macro, std::vector<int>& path);
        std::string fullName(const std::string& name);
        void createNames(const std::vector<Name>& list, const Token* caller);
        void useNames(const std::vector<Name>& list);

        void throwErrors();

        public:

        Checker(const std::vector<Token>& tokens, std::string  fileName)
            : tokens(tokens), fileName(std::move(fileName)) {}

        void check();
    };
}
