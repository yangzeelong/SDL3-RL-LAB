#include "Cli.hpp"
#include "Version.hpp"

#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace game2d {
namespace {

bool IsDecimalDigits(std::string_view text) {
    if (text.empty()) {
        return false;
    }
    for (const char character : text) {
        if (character < '0' || character > '9') {
            return false;
        }
    }
    return true;
}

// Integer options use digits only: from_chars also rejects whitespace and trailing junk, and checking the digits up
// front rejects signs and empty strings as well.
template <typename T>
bool ParseDecimalInteger(std::string_view text, T& value) {
    if (!IsDecimalDigits(text)) {
        return false;
    }
    const char* const first = text.data();
    const char* const last = first + text.size();
    const std::from_chars_result result = std::from_chars(first, last, value, 10);
    return result.ec == std::errc{} && result.ptr == last;
}

// Accepts decimal floating-point notation (including fractions and exponents) only.
bool ParsePositiveSeconds(std::string_view text, double& value) {
    if (text.empty()) {
        return false;
    }
    double parsed = 0.0;
    const char* const first = text.data();
    const char* const last = first + text.size();
    const std::from_chars_result result = std::from_chars(first, last, parsed, std::chars_format::general);
    if (result.ec != std::errc{} || result.ptr != last) {
        return false;
    }
    if (!std::isfinite(parsed) || !(parsed > 0.0)) {
        return false;
    }
    value = parsed;
    return true;
}

std::string Quoted(std::string_view text) { return "'" + std::string(text) + "'"; }

}    // namespace

bool ParseCommandLine(int argc, char* const argv[], AppOptions& options, std::string& error) {
    if (argc < 0 || (argc > 0 && argv == nullptr)) {
        error = "Invalid command-line arguments";
        return false;
    }

    AppOptions parsed;
    bool seenSmoke = false;
    bool seenScreenshot = false;
    bool seenDemo = false;
    bool seenHeadless = false;
    bool seenDisplay = false;
    bool seenSeed = false;
    bool seenHelp = false;
    bool seenVersion = false;

    auto fail = [&error](std::string message) {
        error = std::move(message);
        return false;
    };

    for (int i = 1; i < argc; ++i) {
        if (argv[i] == nullptr) {
            return fail("Invalid command-line argument: null string");
        }
        const std::string_view argument(argv[i]);

        if (argument == "--help" || argument == "-h") {
            if (seenHelp) {
                return fail("Duplicate option: --help");
            }
            if (seenVersion) {
                return fail("--help cannot be combined with --version");
            }
            if (seenSmoke || seenScreenshot || seenDemo || seenHeadless || seenDisplay || seenSeed) {
                return fail("--help cannot be combined with other options");
            }
            seenHelp = true;
            parsed.game.helpRequested = true;
        } else if (argument == "--version" || argument == "-V") {
            if (seenVersion) {
                return fail("Duplicate option: --version");
            }
            if (seenHelp) {
                return fail("--version cannot be combined with --help");
            }
            if (seenSmoke || seenScreenshot || seenDemo || seenHeadless || seenDisplay || seenSeed) {
                return fail("--version cannot be combined with other options");
            }
            seenVersion = true;
            parsed.game.versionRequested = true;
        } else if (seenHelp || seenVersion) {
            // --help and --version are standalone actions: no other token may follow them.
            return fail(std::string(seenHelp ? "--help" : "--version") + " cannot be combined with other options");
        } else if (argument == "--smoke") {
            if (seenSmoke) {
                return fail("Duplicate option: --smoke");
            }
            if (seenScreenshot || seenDemo || seenHeadless) {
                return fail("--smoke cannot be combined with --screenshot, --demo, or --train-headless");
            }
            seenSmoke = true;
            parsed.game.smokeTest = true;
        } else if (argument == "--screenshot") {
            if (i + 1 >= argc || argv[i + 1] == nullptr) {
                return fail("Missing value for --screenshot");
            }
            const std::string_view path(argv[++i]);
            // Screenshot paths are arbitrary strings, so a token beginning with "--" is treated as a missing value.
            if (path.empty()) {
                return fail("Missing value for --screenshot: path must not be empty");
            }
            if (path.size() >= 2 && path[0] == '-' && path[1] == '-') {
                return fail("Missing value for --screenshot");
            }
            if (seenScreenshot) {
                return fail("Duplicate option: --screenshot");
            }
            if (seenSmoke || seenDemo || seenHeadless) {
                return fail("--screenshot cannot be combined with --smoke, --demo, or --train-headless");
            }
            seenScreenshot = true;
            parsed.game.screenshotPath = std::string(path);
        } else if (argument == "--demo") {
            if (i + 1 >= argc || argv[i + 1] == nullptr) {
                return fail("Missing value for --demo");
            }
            const std::string_view text(argv[++i]);
            double seconds = 0.0;
            if (!ParsePositiveSeconds(text, seconds)) {
                return fail("Invalid value for --demo " + Quoted(text) +
                            ": expected a finite number of seconds greater than 0");
            }
            if (seenDemo) {
                return fail("Duplicate option: --demo");
            }
            if (seenSmoke || seenScreenshot || seenHeadless) {
                return fail("--demo cannot be combined with --smoke, --screenshot, or --train-headless");
            }
            seenDemo = true;
            parsed.game.demoSeconds = seconds;
        } else if (argument == "--train-headless") {
            if (i + 1 >= argc || argv[i + 1] == nullptr) {
                return fail("Missing value for --train-headless");
            }
            const std::string_view text(argv[++i]);
            int episodes = 0;
            if (!ParseDecimalInteger(text, episodes) || episodes <= 0) {
                return fail("Invalid value for --train-headless " + Quoted(text) +
                            ": expected an integer greater than 0");
            }
            if (seenHeadless) {
                return fail("Duplicate option: --train-headless");
            }
            if (seenSmoke || seenScreenshot || seenDemo) {
                return fail("--train-headless cannot be combined with --smoke, --screenshot, or --demo");
            }
            seenHeadless = true;
            parsed.headlessEpisodes = episodes;
        } else if (argument == "--display") {
            if (i + 1 >= argc || argv[i + 1] == nullptr) {
                return fail("Missing value for --display");
            }
            const std::string_view text(argv[++i]);
            int displayIndex = 0;
            if (!ParseDecimalInteger(text, displayIndex)) {
                return fail("Invalid value for --display " + Quoted(text) + ": expected an integer from 0 to " +
                            std::to_string(std::numeric_limits<int>::max()));
            }
            if (seenDisplay) {
                return fail("Duplicate option: --display");
            }
            seenDisplay = true;
            parsed.game.displayIndex = displayIndex;
        } else if (argument == "--seed") {
            if (i + 1 >= argc || argv[i + 1] == nullptr) {
                return fail("Missing value for --seed");
            }
            const std::string_view text(argv[++i]);
            uint32_t seed = 0;
            if (!ParseDecimalInteger(text, seed)) {
                return fail("Invalid value for --seed " + Quoted(text) + ": expected an integer from 0 to " +
                            std::to_string(std::numeric_limits<uint32_t>::max()));
            }
            if (seenSeed) {
                return fail("Duplicate option: --seed");
            }
            seenSeed = true;
            parsed.game.seed = seed;
        } else {
            return fail("Unknown option or argument: " + Quoted(argument));
        }
    }

    options = parsed;
    error.clear();
    return true;
}

void PrintUsage(std::FILE* stream) {
    std::fputs(
        "Usage: SDL3-RLDemo [--smoke] [--screenshot <path>] [--demo <seconds>] [--train-headless <episodes>] "
        "[--display <index>] [--seed <n>] [--help] [--version]\n",
        stream);
}

void PrintVersion(std::FILE* stream) { std::fprintf(stream, "SDL3-RLDemo %s\n", kVersion); }

}    // namespace game2d
