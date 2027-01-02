#pragma once

#include <filesystem>
#include <string>

namespace Rune {
    // Hela sökvägen till en @include. Den letar i samma mapp som filen den står i.
    inline std::string includePath(const std::string& file, const std::string& name) {
        std::filesystem::path folder = std::filesystem::path(file).parent_path();

        // lexically_normal gör Stdlib/../std.rasm till std.rasm
        return (folder / name).lexically_normal().generic_string();
    }
}
