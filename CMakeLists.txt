cmake_minimum_required(VERSION 3.25)
project(Titan LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Alla .cpp och .hpp i src/ och dess undermappar följer med automatiskt.
#   src/Titan/   maskinen
#   src/Rune/    språket
file(GLOB_RECURSE TITAN_FILES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.hpp
)

add_executable(Titan main.cpp ${TITAN_FILES})

# Include utgår från src/, så man skriver mapp och fil:
#   #include "Titan/RAM/RAM.hpp"
target_include_directories(Titan PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

# Sökvägar som går att använda i all kod, oavsett var programmet startas:
#   RASM_DIR   mappen med .rasm-filerna, t.ex. RASM_DIR "/exemple.rasm"
#   TITAN_BIN  hela sökvägen till titan.bin
set(RASM_FOLDER ${CMAKE_CURRENT_SOURCE_DIR}/src/Rune/rasm)
target_compile_definitions(Titan PRIVATE
    RASM_DIR="${RASM_FOLDER}"
    TITAN_BIN="${RASM_FOLDER}/titan.bin"
)

# Lägg in C++-biblioteken i .exe-filen, så att den går att starta utanför CLion.
if (MINGW)
    target_link_options(Titan PRIVATE -static)
endif()

# Fönstret använder Windows egna bibliotek, och SDL2 på Linux (sudo apt install libsdl2-dev).
if (WIN32)
    target_link_libraries(Titan PRIVATE gdi32 winmm)
else()
    find_package(SDL2 REQUIRED)
    target_link_libraries(Titan PRIVATE SDL2::SDL2)
endif()
