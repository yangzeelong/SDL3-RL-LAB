#ifndef GAME2D_CLI_HPP_
#define GAME2D_CLI_HPP_

#include "engine/Game.hpp"

#include <cstdio>
#include <string>

namespace game2d {

struct AppOptions {
    GameOptions game;
    int headlessEpisodes = 0;    // > 0 runs headless training and exits without creating a window
};

// Parses argv[1..argc) using the strict command-line contract; argv[0] is treated as the program name.
// On success, options contains the parsed values with unspecified fields at their defaults and error is
// cleared. On failure, options is left unchanged and error contains a human-readable reason.
bool ParseCommandLine(int argc, char* const argv[], AppOptions& options, std::string& error);

// Writes the command-line usage line to stream.
void PrintUsage(std::FILE* stream);

// Writes the program name and version line to stream.
void PrintVersion(std::FILE* stream);

}    // namespace game2d

#endif    // GAME2D_CLI_HPP_
