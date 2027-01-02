#include "Tokenizer.hpp"

using namespace Rune;

void Tokenizer::open(std::string fileName) {
    file.open(fileName);
    name = fileName;

    if (!file.is_open()) {
        throw std::runtime_error("Unable open file");
    }
}

void Tokenizer::pollToken(std::string word) {
    if (word.empty()) {
        return;
    }

    TokenType type = TokenType::Identifier;
    int start = column - (int)word.size();

    if      (word == "mov")      { type = TokenType::Move; }
    else if (word == "add")      { type = TokenType::Add; }
    else if (word == "sub")      { type = TokenType::Sub; }
    else if (word == "lod")      { type = TokenType::Load; }
    else if (word == "sto")      { type = TokenType::Store; }
    else if (word == "lodm")     { type = TokenType::LoadMacro; }
    else if (word == "stom")     { type = TokenType::StoreMacro; }
    else if (word == "cmp")      { type = TokenType::Compare; }
    else if (word == "and")      { type = TokenType::And; }
    else if (word == "nor")      { type = TokenType::Nor; }
    else if (word == "syscall")  { type = TokenType::Syscall; }

    else if (word == "a")        { type = TokenType::A; }
    else if (word == "b")        { type = TokenType::B; }
    else if (word == "c")        { type = TokenType::C; }
    else if (word == "d")        { type = TokenType::D; }
    else if (word == "e")        { type = TokenType::E; }
    else if (word == "f")        { type = TokenType::F; }
    else if (word == "r")        { type = TokenType::R; }
    else if (word == "mp")       { type = TokenType::MP; }
    else if (word == "mm")       { type = TokenType::MM; }
    else if (word == "mb")       { type = TokenType::MB; }
    else if (word == "sp")       { type = TokenType::SP; }
    else if (word == "pc")       { type = TokenType::PC; }
    else if (word == "fl")       { type = TokenType::FL; }

    else if (word == "@org")     { type = TokenType::Org; }
    else if (word == "@define")  { type = TokenType::Define; }
    else if (word == "@macro")   { type = TokenType::Macro; }
    else if (word == "@end")     { type = TokenType::End; }
    else if (word == "@include") { type = TokenType::Include; }
    else if (word == "@store")   { type = TokenType::StoreData; }

    else if (word[0] == '%' && word[1] == 'r') { type = TokenType::RegisterArg; }
    else if (word[0] == '%' && word[1] == 'i') { type = TokenType::ValueArg; }

    else if (word == ":")        { type = TokenType::Colon; }
    else if (word[0] == '\'')    { type = TokenType::Character; }
    else if (word[0] == '"')     { type = TokenType::String; }
    else if (word[0] == '$')     { type = TokenType::Hex; word.erase(0, 1); }
    else if (word.starts_with("0b")) { type = TokenType::Binary; word.erase(0, 2); }
    else if (word[0] >= '0' && word[0] <= '9') { type = TokenType::Number; }

    // "std.rasm" blir std.rasm. Saknas sista " får det vara kvar, så att Checkern ser felet.
    if (type == TokenType::String && word.size() >= 2 && word.back() == '"') {
        word = word.substr(1, word.size() - 2);
    }

    tokens.push_back({type, word, line, start, name});
}

void Tokenizer::read() {
    std::string text;

    while (std::getline(file, text)) {
        // Windows avslutar rader med \r\n, och Linux lämnar kvar \r
        if (!text.empty() && text.back() == '\r') text.pop_back();

        std::string word;

        line++;
        column = 0;

        for (auto& c : text) {
            if (c == ';') {
                break;
            }

            switch (c) {
                case ' ': pollToken(word); word.clear(); break;
                case ':': pollToken(word); column++; pollToken(":"); word.clear(); column--; break;
                default: word.push_back(c); break;
            }

            column++;
        }

        pollToken(word);
    }
}
