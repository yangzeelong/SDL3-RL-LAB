#include "Cli.hpp"
#include "TestSupport.hpp"

#include <string>
#include <vector>

namespace {

using Arguments = std::vector<std::string>;

struct ParseResult {
    bool ok = false;
    game2d::AppOptions options;
    std::string error;
};

// Copies the tokens into mutable storage and prepends argv[0], which ParseCommandLine treats as the program name.
ParseResult ParseArguments(const Arguments& arguments) {
    Arguments storage;
    storage.reserve(arguments.size() + 1);
    storage.emplace_back("SDL3-RLDemo");
    storage.insert(storage.end(), arguments.begin(), arguments.end());

    std::vector<char*> argv;
    argv.reserve(storage.size());
    for (std::string& argument : storage) {
        argv.push_back(argument.data());
    }

    ParseResult result;
    result.ok = game2d::ParseCommandLine(static_cast<int>(argv.size()), argv.data(), result.options, result.error);
    return result;
}

}    // namespace

TEST_CASE("Cli parses headless training options") {
    const ParseResult result = ParseArguments({"--train-headless", "250", "--seed", "7"});
    CHECK(result.ok);
    CHECK_EQ(result.options.headlessEpisodes, 250);
    CHECK_EQ(result.options.game.seed, 7u);
    CHECK(result.error.empty());
}

TEST_CASE("Cli rejects invalid headless episode counts") {
    CHECK_FALSE(ParseArguments({"--train-headless", "0"}).ok);
    CHECK_FALSE(ParseArguments({"--train-headless", "-5"}).ok);
    CHECK_FALSE(ParseArguments({"--train-headless", "1.5"}).ok);
    CHECK_FALSE(ParseArguments({"--train-headless"}).ok);
}

TEST_CASE("Cli rejects conflicting modes") {
    CHECK_FALSE(ParseArguments({"--train-headless", "10", "--smoke"}).ok);
    CHECK_FALSE(ParseArguments({"--train-headless", "10", "--demo", "1"}).ok);
    CHECK_FALSE(ParseArguments({"--smoke", "--screenshot", "out.png"}).ok);
    CHECK_FALSE(ParseArguments({"--demo", "1", "--screenshot", "out.png"}).ok);
}

TEST_CASE("Cli keeps help and version standalone") {
    const ParseResult help = ParseArguments({"--help"});
    CHECK(help.ok);
    CHECK(help.options.game.helpRequested);
    CHECK_FALSE(ParseArguments({"--help", "--seed", "1"}).ok);

    const ParseResult version = ParseArguments({"-V"});
    CHECK(version.ok);
    CHECK(version.options.game.versionRequested);
    CHECK_FALSE(ParseArguments({"--version", "--smoke"}).ok);
}

TEST_CASE("Cli validates numeric ranges") {
    CHECK(ParseArguments({"--seed", "4294967295"}).ok);
    CHECK_FALSE(ParseArguments({"--seed", "4294967296"}).ok);
    CHECK_FALSE(ParseArguments({"--seed", "-1"}).ok);
    CHECK(ParseArguments({"--demo", "0.25"}).ok);
    CHECK_FALSE(ParseArguments({"--demo", "0"}).ok);
    CHECK_FALSE(ParseArguments({"--demo", "nan"}).ok);
    CHECK(ParseArguments({"--display", "2"}).ok);
    CHECK_FALSE(ParseArguments({"--display", "-1"}).ok);
}

TEST_CASE("Cli rejects unknown and duplicate options") {
    CHECK_FALSE(ParseArguments({"--bogus"}).ok);
    CHECK_FALSE(ParseArguments({"--seed", "1", "--seed", "2"}).ok);
    CHECK_FALSE(ParseArguments({"--smoke", "--smoke"}).ok);
    CHECK_FALSE(ParseArguments({"--screenshot", ""}).ok);
    CHECK_FALSE(ParseArguments({"--screenshot", "--smoke"}).ok);
}
