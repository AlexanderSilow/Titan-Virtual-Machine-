#include "Checker.hpp"

#include <algorithm>
#include <fstream>
#include <stdexcept>

#include "Rune/ASM/Include.hpp"
#include "Rune/ASM/Tokenizer/Tokenizer.hpp"

using namespace Rune;

// ---------------------------------------------------------------- Hjälp

void Checker::error(const Token& token, const std::string& message) {
    // Samma fel på samma ställe visas bara en gång
    for (auto& e : errors) {
        if (e.token.file == token.file && e.token.line == token.line &&
            e.token.column == token.column && e.message == message) return;
    }

    errors.push_back({token, message});
}

// Finns det en token till på samma rad?
bool Checker::hasNext() {
    return index + 1 < tokens.size() && tokens[index + 1].line == tokens[index].line &&
                                        tokens[index + 1].file == tokens[index].file;
}

bool Checker::nextIsColon() {
    return hasNext() && tokens[index + 1].type == TokenType::Colon;
}

void Checker::skipLine() {
    while (hasNext()) index++;
}

void Checker::addName(NameType type, const Token& token, int macro) {
    if (currentMacro == -1) names.push_back({type, token, macro});
    else                    macros[currentMacro].names.push_back({type, token, macro});
}

bool Checker::isRegister(const Token& token) {
    switch (token.type) {
        case TokenType::A:
        case TokenType::B:
        case TokenType::C:
        case TokenType::D:
        case TokenType::E:
        case TokenType::F:
        case TokenType::R:
        case TokenType::MP:
        case TokenType::MM:
        case TokenType::MB:
        case TokenType::SP:
        case TokenType::PC:
        case TokenType::FL: return true;
        default: return false;
    }
}

bool Checker::isInstruction(const Token& token) {
    switch (token.type) {
        case TokenType::Move:
        case TokenType::Add:
        case TokenType::Sub:
        case TokenType::Load:
        case TokenType::Store:
        case TokenType::LoadMacro:
        case TokenType::StoreMacro:
        case TokenType::Compare:
        case TokenType::And:
        case TokenType::Nor:
        case TokenType::Syscall: return true;
        default: return false;
    }
}

// Något som kan stå efter en instruktion eller ett macro
bool Checker::isOperand(const Token& token) {
    if (isRegister(token)) return true;

    switch (token.type) {
        case TokenType::Identifier:
        case TokenType::Number:
        case TokenType::Hex:
        case TokenType::Binary:
        case TokenType::Character:
        case TokenType::String:
        case TokenType::RegisterArg:
        case TokenType::ValueArg: return true;
        default: return false;
    }
}

bool Checker::isKnown(const std::string& name) {
    for (auto& k : known) {
        if (k.name == name) return true;
    }
    return false;
}

bool Checker::isMacro(const std::string& name) {
    for (auto& macro : macros) {
        if (macro.name.value == name) return true;
    }
    return false;
}

// Hur många bokstäver som måste ändras för att a ska bli b. Två som bytt plats räknas som en.
static int distance(const std::string& a, const std::string& b) {
    std::vector<std::vector<int>> d(a.size() + 1, std::vector<int>(b.size() + 1));

    for (size_t x = 0; x <= a.size(); x++) d[x][0] = (int)x;
    for (size_t y = 0; y <= b.size(); y++) d[0][y] = (int)y;

    for (size_t x = 1; x <= a.size(); x++) {
        for (size_t y = 1; y <= b.size(); y++) {
            int change = d[x - 1][y - 1];
            if (a[x - 1] != b[y - 1]) change++;

            d[x][y] = std::min(change, std::min(d[x - 1][y] + 1, d[x][y - 1] + 1));

            if (x > 1 && y > 1 && a[x - 1] == b[y - 2] && a[x - 2] == b[y - 1]) {
                d[x][y] = std::min(d[x][y], d[x - 2][y - 2] + 1);
            }
        }
    }

    return d[a.size()][b.size()];
}

// Ger ", did you mean 'mov'?" eller ingenting
std::string Checker::suggestion(const std::string& word, const std::vector<std::string>& words) {
    if (word.size() < 3) return "";

    std::string best;
    int bestDistance = 2;
    if (word.size() > 5) bestDistance = 3;

    for (auto& w : words) {
        int d = distance(word, w);
        if (d < bestDistance) {
            bestDistance = d;
            best = w;
        }
    }

    if (best.empty()) return "";
    return ", did you mean '" + best + "'?";
}

std::string Checker::describe(const MacroInfo& macro) {
    std::string text = macro.name.value;
    for (auto& argument : macro.arguments) text += " " + argument.value;
    return "'" + text + "'";
}

// ---------------------------------------------------------------- Steg 0: läs in filerna i @include

// Mappen som main.rasm ligger i, med / på slutet
std::string Checker::folder() {
    return fileName.substr(0, fileName.find_last_of("/\\") + 1);
}

// "line 5", eller "std.rasm:5" om det är i en annan fil
std::string Checker::place(const Token& made, const Token& now) {
    if (made.file == now.file) return "line " + std::to_string(made.line);
    return made.file + ":" + std::to_string(made.line);
}

// Byter ut @include "fil" mot det som står i filen.
// Det händer bara i Checkerns egen kopia, assemblern gör sin egen include.
void Checker::readIncludes() {
    files.push_back(fileName.substr(folder().size()));
    for (auto& token : tokens) token.file = files[0];

    for (index = 0; index < tokens.size(); index++) {
        if (tokens[index].type != TokenType::Include || !hasNext()) continue;

        Token name = tokens[index + 1];

        // Saknas citattecken säger checkStatement till senare
        if (name.type != TokenType::String || name.value[0] == '"') continue;

        std::string path = includePath(name.file, name.value);

        if (path == files[0]) {
            error(name, "'" + name.value + "' is the file you start from, it can not be included");
            continue;
        }

        // Filen är redan med, så hoppa över den precis som assemblern
        if (std::find(files.begin(), files.end(), path) != files.end()) {
            tokens.erase(tokens.begin() + index, tokens.begin() + index + 2);
            index--;
            continue;
        }

        std::ifstream exists(folder() + path);
        if (name.value.empty() || !exists.is_open()) {
            error(name, "Can not find the file '" + name.value + "'");
            continue;
        }

        files.push_back(path);

        Tokenizer tokenizer;
        tokenizer.open(folder() + path);
        tokenizer.read();
        for (auto& token : tokenizer.get()) token.file = path;

        tokens.erase(tokens.begin() + index, tokens.begin() + index + 2);
        tokens.insert(tokens.begin() + index, tokenizer.get().begin(), tokenizer.get().end());

        // Börja om på samma plats, filen kan ha en egen @include
        index--;
    }
}

// ---------------------------------------------------------------- Steg 1: hitta alla macros

void Checker::findMacros() {
    for (index = 0; index < tokens.size(); index++) {
        if (tokens[index].type != TokenType::Macro) continue;

        size_t position = index;
        if (!hasNext() || tokens[index + 1].type != TokenType::Identifier) continue;
        index++;

        MacroInfo macro = {tokens[index], {}, position, {}};

        while (hasNext() && (tokens[index + 1].type == TokenType::RegisterArg ||
                             tokens[index + 1].type == TokenType::ValueArg)) {
            index++;
            macro.arguments.push_back(tokens[index]);
        }

        macros.push_back(macro);
    }
}

// Två macros får ha samma namn om de har olika många argument, eller olika sorter
void Checker::compareMacros() {
    for (size_t i = 0; i < macros.size(); i++) {
        for (size_t j = 0; j < i; j++) {
            if (macros[i].name.value != macros[j].name.value) continue;
            if (macros[i].arguments.size() != macros[j].arguments.size()) continue;

            bool same = true;
            for (size_t k = 0; k < macros[i].arguments.size(); k++) {
                if (macros[i].arguments[k].type != macros[j].arguments[k].type) same = false;
            }

            if (!same) continue;

            error(macros[i].name, "Macro " + describe(macros[i]) + " already exists on " + place(macros[j].name, macros[i].name));
            break;
        }
    }
}

// ---------------------------------------------------------------- Steg 2: kolla varje rad

void Checker::checkStatement() {
    Token token = tokens[index];

    if (token.type == TokenType::Macro)      { checkMacro(); return; }
    if (nextIsColon())                       { checkLabel(); return; }
    if (isInstruction(token))                { checkInstruction(); return; }
    if (token.type == TokenType::Define)     { checkDefine(); return; }
    if (token.type == TokenType::Identifier) { checkCall(); return; }

    if (token.type == TokenType::End) {
        if (currentMacro == -1) error(token, "@end without a @macro");
        currentMacro = -1;
        return;
    }

    if (token.type == TokenType::Org || token.type == TokenType::StoreData) {
        if (!hasNext()) {
            error(token, token.value + " needs a value");
            return;
        }

        index++;
        if (isRegister(tokens[index])) {
            error(tokens[index], token.value + " needs a value, but '" + tokens[index].value + "' is a register");
            skipLine();
            return;
        }

        // @org räknas ut direkt, så namnet måste redan finnas
        if (!checkValue(tokens[index], token.value, token.type == TokenType::Org)) { skipLine(); return; }
        checkNothingLeft(token.value);
        return;
    }

    if (token.type == TokenType::Include) {
        if (!hasNext() || tokens[index + 1].type != TokenType::String)
            error(token, "@include needs a file name in quotes, like \"std.rasm\"");
        else if (tokens[index + 1].value[0] == '"')
            error(tokens[index + 1], "Missing \" at the end");
        skipLine();
        return;
    }

    if (token.type == TokenType::Colon) error(token, "':' without a name in front of it");
    else error(token, "A line can not start with '" + token.value + "'");
    skipLine();
}

void Checker::checkLabel() {
    Token name = tokens[index];
    index++;    // kolonet

    if (isInstruction(name))   { error(name, "'" + name.value + "' is an instruction, a label can not have that name"); return; }
    if (isRegister(name))      { error(name, "'" + name.value + "' is a register, a label can not have that name"); return; }
    if (name.type == TokenType::Number || name.type == TokenType::Binary) { error(name, "A label can not start with a digit"); return; }
    if (name.type != TokenType::Identifier) { error(name, "'" + name.value + "' can not be the name of a label"); return; }

    if (isMacro(name.value)) { error(name, "'" + name.value + "' is already the name of a macro"); return; }

    addName(NameType::Label, name);
}

void Checker::checkMacro() {
    Token start = tokens[index];

    if (currentMacro != -1) {
        error(macros[currentMacro].name, "Macro '" + macros[currentMacro].name.value + "' has no @end before the next @macro");
        currentMacro = -1;
    }

    // Vilket av macrona är det här?
    for (size_t i = 0; i < macros.size(); i++) {
        if (macros[i].position == index) currentMacro = (int)i;
    }

    if (currentMacro == -1) {
        if (!hasNext()) error(start, "@macro needs a name");
        else error(tokens[index + 1], "'" + tokens[index + 1].value + "' can not be the name of a macro");

        // Hoppa förbi hela macrot, annars blir varje rad i det ett fel
        while (index + 1 < tokens.size() && tokens[index].type != TokenType::End) index++;
        return;
    }

    MacroInfo& macro = macros[currentMacro];
    index += 1 + macro.arguments.size();

    for (size_t i = 0; i < macro.arguments.size(); i++) {
        std::string value = macro.arguments[i].value;
        if (value.size() != 3 || value[2] < '0' || value[2] > '5')
            error(macro.arguments[i], "'" + value + "' does not exist, there are only %r0-%r5 and %i0-%i5");

        for (size_t j = 0; j < i; j++) {
            if (macro.arguments[j].value == value) error(macro.arguments[i], "'" + value + "' is used twice");
        }
    }

    if (!hasNext()) {
        error(tokens[index], "Missing ':' after the macro");
        return;
    }

    index++;
    if (tokens[index].type != TokenType::Colon) {
        error(tokens[index], "Expected %r0-%r5, %i0-%i5 or ':', but got '" + tokens[index].value + "'");
        skipLine();
    }
}

void Checker::checkDefine() {
    Token define = tokens[index];

    if (!hasNext()) { error(define, "@define needs a name and a value"); return; }
    index++;
    Token name = tokens[index];

    if (name.type != TokenType::Identifier) {
        error(name, "'" + name.value + "' can not be the name of a @define");
        skipLine();
        return;
    }

    if (!hasNext()) { error(name, "'" + name.value + "' needs a value"); return; }
    index++;

    if (isRegister(tokens[index])) {
        error(tokens[index], "@define needs a value, but '" + tokens[index].value + "' is a register");
        skipLine();
        return;
    }
    if (!checkValue(tokens[index], "@define", true)) { skipLine(); return; }

    if (isMacro(name.value)) error(name, "'" + name.value + "' is already the name of a macro");
    else addName(NameType::Define, name);

    checkNothingLeft("@define");
}

void Checker::checkInstruction() {
    Token instruction = tokens[index];
    std::string name = instruction.value;
    bool isLoad  = instruction.type == TokenType::Load  || instruction.type == TokenType::LoadMacro;
    bool isStore = instruction.type == TokenType::Store || instruction.type == TokenType::StoreMacro;

    if (instruction.type == TokenType::Syscall) {
        checkNothingLeft(name);
        return;
    }

    if (!hasNext()) {
        if (isLoad)       error(instruction, "'" + name + "' needs a register");
        else if (isStore) error(instruction, "'" + name + "' needs a register or a value");
        else              error(instruction, "'" + name + "' needs a register and a value");
        return;
    }

    index++;

    if (isStore) {
        if (!checkValue(tokens[index], name)) { skipLine(); return; }
        checkNothingLeft(name);
        return;
    }

    if (!checkRegister(tokens[index], name)) { skipLine(); return; }

    if (!isLoad) {
        if (!hasNext()) {
            error(tokens[index], "'" + name + " " + tokens[index].value + "' needs a register or a value at the end");
            return;
        }

        index++;
        if (!checkValue(tokens[index], name)) { skipLine(); return; }
    }

    checkNothingLeft(name);
}

void Checker::checkCall() {
    Token name = tokens[index];
    size_t position = index;

    if (!isMacro(name.value)) {
        checkUnknownWord();
        skipLine();
        return;
    }

    std::vector<Token> arguments;
    bool correct = true;

    while (hasNext() && isOperand(tokens[index + 1])) {
        index++;

        arguments.push_back(tokens[index]);
        if (!checkValue(tokens[index], name.value)) correct = false;
    }

    // Assemblern räknar allt på raden som argument, så inget annat får stå efter
    if (hasNext()) {
        error(tokens[index + 1], "'" + tokens[index + 1].value + "' can not be on the same line as macro '" + name.value + "'");
        skipLine();
        return;
    }

    if (!correct) return;

    std::string exists;
    int found = -1;
    size_t mostArguments = 0;

    for (size_t i = 0; i < macros.size(); i++) {
        if (macros[i].name.value != name.value) continue;

        if (!exists.empty()) exists += " or ";
        exists += describe(macros[i]);
        mostArguments = std::max(mostArguments, macros[i].arguments.size());

        if (macros[i].arguments.size() != arguments.size()) continue;

        bool match = true;
        for (size_t j = 0; j < arguments.size(); j++) {
            bool wantsRegister = macros[i].arguments[j].type == TokenType::RegisterArg;
            bool gotRegister   = isRegister(arguments[j]) || arguments[j].type == TokenType::RegisterArg;
            if (wantsRegister != gotRegister) match = false;
        }

        if (match && found == -1) found = (int)i;
    }

    if (found == -1) {
        Token where = name;
        if (arguments.size() > mostArguments) where = arguments[mostArguments];
        error(where, "Wrong arguments for macro '" + name.value + "', it should be " + exists);
        return;
    }

    if (currentMacro == -1 && macros[found].position > position) {
        error(name, "Macro " + describe(macros[found]) + " is made on " + place(macros[found].name, name) +
                    ", it has to be above the place where it is used");
        return;
    }

    addName(NameType::Call, name, found);
}

void Checker::checkUnknownWord() {
    Token token = tokens[index];
    std::string word = token.value;

    if (word.find('\t') != std::string::npos) {
        error(token, "There is a tab here, use spaces instead");
        return;
    }

    if (word[0] == '@') {
        error(token, "Unknown directive '" + word + "'" +
                     suggestion(word, {"@org", "@define", "@macro", "@end", "@include", "@store"}));
        return;
    }

    std::vector<std::string> words = {"mov", "add", "sub", "lod", "sto", "lodm", "stom", "cmp", "and", "nor", "syscall"};
    for (auto& macro : macros) words.push_back(macro.name.value);

    std::string help = suggestion(word, words);
    if (help.empty() && !hasNext()) help = ", if it is a label it needs a ':'";

    error(token, "Unknown instruction or macro '" + word + "'" + help);
}

bool Checker::checkRegister(const Token& token, const std::string& owner) {
    if (isRegister(token)) return true;
    if (token.type == TokenType::RegisterArg) return checkArgument(token);

    error(token, "'" + owner + "' needs a register here, but got '" + token.value + "'");
    return false;
}

// Ett tal, ett namn eller en register
bool Checker::checkValue(const Token& token, const std::string& owner, bool above) {
    std::string value = token.value;

    if (isRegister(token)) return true;
    if (token.type == TokenType::RegisterArg || token.type == TokenType::ValueArg) return checkArgument(token);

    if (token.type == TokenType::Number || token.type == TokenType::Hex || token.type == TokenType::Binary) {
        std::string digits = "0123456789";
        int base = 10;

        if (token.type == TokenType::Hex) {
            digits = "0123456789abcdefABCDEF";
            base = 16;
            value = "$" + value;
        }
        if (token.type == TokenType::Binary) {
            digits = "01";
            base = 2;
            value = "0b" + value;
        }

        if (token.value.empty() || token.value.find_first_not_of(digits) != std::string::npos) {
            error(token, "'" + value + "' is not a number");
            return false;
        }

        // Räkna ut talet själv, så att ett jättelångt tal inte kraschar
        int number = 0;
        for (char c : token.value) {
            int digit = 0;
            if (c >= '0' && c <= '9') digit = c - '0';
            if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
            if (c >= 'A' && c <= 'F') digit = c - 'A' + 10;
            number = number * base + digit;

            if (number > 0xFFFF) {
                error(token, "'" + value + "' is too big, the biggest number is 65535 ($FFFF)");
                return false;
            }
        }
        return true;
    }

    if (token.type == TokenType::String) {
        if (value[0] == '"') error(token, "Missing \" at the end");
        else                 error(token, "Text does not work yet: \"" + value + "\"");
        return false;
    }

    if (token.type == TokenType::Character) {
        error(token, "Text does not work yet: " + value);
        return false;
    }

    if (token.type == TokenType::Identifier) {
        if (value[0] == '-') {
            error(token, "There are no negative numbers, use 'sub' instead of '" + value + "'");
            return false;
        }
        if (value[0] == '@' || value[0] == '%' || value.find('\t') != std::string::npos) {
            error(token, "'" + value + "' is not a value");
            return false;
        }

        if (above) addName(NameType::UseAbove, token);
        else       addName(NameType::Use, token);
        return true;
    }

    error(token, "'" + owner + "' needs a value here, but got '" + value + "'");
    return false;
}

// %r0 och %i0 finns bara inuti ett macro som har dem
bool Checker::checkArgument(const Token& token) {
    if (currentMacro == -1) {
        error(token, "'" + token.value + "' only works inside a @macro");
        return false;
    }

    for (auto& argument : macros[currentMacro].arguments) {
        if (argument.value == token.value) return true;
    }

    error(token, "Macro " + describe(macros[currentMacro]) + " has no argument '" + token.value + "'");
    return false;
}

void Checker::checkNothingLeft(const std::string& owner) {
    if (!hasNext() || !isOperand(tokens[index + 1])) return;

    // Ett namn kan vara början på något nytt, det kollas för sig
    if (tokens[index + 1].type == TokenType::Identifier) return;

    error(tokens[index + 1], "'" + tokens[index + 1].value + "' is too much after '" + owner + "'");
    skipLine();
}

// ---------------------------------------------------------------- Steg 3: kolla namnen

// Ett macro som kör sig självt tar aldrig slut
bool Checker::checkLoop(int macro, std::vector<int>& path) {
    for (int m : path) {
        if (m == macro) return true;
    }

    path.push_back(macro);
    for (auto& name : macros[macro].names) {
        if (name.type == NameType::Call && checkLoop(name.macro, path)) return true;
    }
    path.pop_back();

    return false;
}

// .loop hör till senaste vanliga label, precis som i assemblern
std::string Checker::fullName(const std::string& name) {
    if (name[0] == '.') return scope + name;
    return name;
}

void Checker::createNames(const std::vector<Name>& list, const Token* caller) {
    for (auto& name : list) {
        Token where = name.token;
        if (caller != nullptr) where = *caller;

        if (name.type == NameType::Call) {
            createNames(macros[name.macro].names, &where);
            continue;
        }

        if (name.type == NameType::UseAbove && !isKnown(fullName(name.token.value))) {
            error(name.token, "'" + name.token.value + "' has to be made above this line");
        }

        if (name.type == NameType::Label || name.type == NameType::Define) {
            std::string full = fullName(name.token.value);
            bool exists = false;

            for (auto& k : known) {
                if (k.name != full) continue;
                exists = true;

                if (caller != nullptr)
                    error(where, "Macro '" + where.value + "' makes '" + full + "', but it already exists on " + place(k.token, where));
                else
                    error(where, "'" + full + "' already exists on " + place(k.token, where));
                break;
            }

            if (!exists) known.push_back({full, where});
            if (name.type == NameType::Label && name.token.value[0] != '.') scope = name.token.value;
        }
    }
}

void Checker::useNames(const std::vector<Name>& list) {
    for (auto& name : list) {
        if (name.type == NameType::Call) useNames(macros[name.macro].names);

        if (name.type == NameType::Label && name.token.value[0] != '.') scope = name.token.value;

        if (name.type == NameType::Use && !isKnown(fullName(name.token.value))) {
            std::vector<std::string> words;
            for (auto& k : known) {
                // Visa .loop och inte main.loop när det är samma label man är i
                if (!scope.empty() && k.name.rfind(scope + ".", 0) == 0) words.push_back(k.name.substr(scope.size()));
                else words.push_back(k.name);
            }

            error(name.token, "There is no label or @define called '" + name.token.value + "'" +
                              suggestion(name.token.value, words));
        }
    }
}

// ---------------------------------------------------------------- Allt ihop

void Checker::check() {
    readIncludes();
    findMacros();
    compareMacros();

    for (index = 0; index < tokens.size(); index++) checkStatement();

    if (currentMacro != -1) {
        error(macros[currentMacro].name, "Macro '" + macros[currentMacro].name.value + "' has no @end");
        currentMacro = -1;
    }

    bool loop = false;
    for (size_t i = 0; i < macros.size(); i++) {
        std::vector<int> path;
        if (checkLoop((int)i, path)) {
            error(macros[i].name, "Macro '" + macros[i].name.value + "' runs itself and never ends");
            loop = true;
        }
    }

    if (!loop) {
        createNames(names, nullptr);
        scope = "";
        useNames(names);
    }

    if (!errors.empty()) throwErrors();
}

void Checker::throwErrors() {
    std::string text;

    // En fil i taget, main.rasm först
    for (auto& fileInError : files) {
        std::vector<Error> list;
        for (auto& e : errors) {
            if (e.token.file == fileInError) list.push_back(e);
        }

        // Sortera så att de kommer i samma ordning som i filen
        for (size_t i = 0; i < list.size(); i++) {
            for (size_t j = i + 1; j < list.size(); j++) {
                bool before = list[j].token.line < list[i].token.line ||
                             (list[j].token.line == list[i].token.line && list[j].token.column < list[i].token.column);
                if (before) std::swap(list[i], list[j]);
            }
        }

        // Läs in raderna igen för att kunna visa dem
        std::vector<std::string> lines;
        std::ifstream file(folder() + fileInError);
        std::string line;
        while (std::getline(file, line)) lines.push_back(line);

        for (auto& e : list) {
            std::string number = std::to_string(e.token.line);
            text += fileInError + ":" + number + ": " + e.message + "\n";

            if (e.token.line >= 1 && e.token.line <= (int)lines.size()) {
                size_t length = e.token.value.size();
                if (e.token.type == TokenType::Hex) length++;   // $ är borttaget ur value
                if (e.token.type == TokenType::Binary) length += 2;   // 0b är borttaget ur value
                if (e.token.type == TokenType::String && e.token.value[0] != '"') length += 2;   // båda " är borttagna

                text += "  " + number + " | " + lines[e.token.line - 1] + "\n";
                text += "  " + std::string(number.size(), ' ') + " | " + std::string(e.token.column, ' ') +
                        std::string(length, '^') + "\n";
            }
            text += "\n";
        }
    }

    if (errors.size() == 1) text += "1 error";
    else                    text += std::to_string(errors.size()) + " errors";

    throw std::runtime_error(text);
}
