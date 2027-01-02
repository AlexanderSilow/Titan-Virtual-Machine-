#pragma once
#include <string>

namespace Rune {
    enum class TokenType {
        // Instruktioner
        Move, Add, Sub, Load, Store, LoadMacro, StoreMacro, Compare, And, Nor, Syscall,

        // Register
        A, B, C, D, E, F, R, MP, MM, MB, SP, PC, FL,

        // Skrivs med @
        Org, Define, Macro, End, Include, StoreData,

        // Värden
        Identifier,    // loop  main  score  .again
        Number,        // 10
        Hex,           // $8000
        Binary,        // 0b00011000
        Character,     // 'A'
        String,        // "std.rasm"

        // Argument i macros
        RegisterArg,   // %r0
        ValueArg,      // %i0

        Colon,         // :
        EndOfFile,     // filen är slut
    };

    struct Token {
        TokenType type;
        std::string value;

        // Var i filen den står, för felmeddelanden
        int line   = 0;
        int column = 0;
        std::string file;
    };
}
