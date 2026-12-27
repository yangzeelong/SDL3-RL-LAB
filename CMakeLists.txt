cmake_minimum_required(VERSION 3.24)
project(SDL3_RLDemo VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)

include(FetchContent)
include(CTest)

# Generated version header: the single source of truth for the reported version string.
configure_file(cmake/Version.hpp.in ${CMAKE_BINARY_DIR}/generated/Version.hpp @ONLY)

# SDL3: window, 2D renderer, PNG/BMP surface loading & saving, input, audio
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL3_ARCHIVE_URL
    "https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz"
    CACHE STRING "SDL3 source archive URL")
set(SDL3_ARCHIVE_SHA256
    "60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427"
    CACHE STRING "SDL3 source archive SHA256")
FetchContent_Declare(SDL3
    URL "${SDL3_ARCHIVE_URL}"
    URL_HASH "SHA256=${SDL3_ARCHIVE_SHA256}"
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(SDL3)

# glm: math library (header-only)
set(GLM_ARCHIVE_URL
    "https://github.com/g-truc/glm/archive/8d1fd52e5ab5590e2c81768ace50c72bae28f2ed.tar.gz"
    CACHE STRING "GLM source archive URL")
set(GLM_ARCHIVE_SHA256
    "36eefbae41503e6822e8d9e1b4cc85c6a6621f17676f6258aaf0a64c2de0a09c"
    CACHE STRING "GLM source archive SHA256")
FetchContent_Declare(glm
    URL "${GLM_ARCHIVE_URL}"
    URL_HASH "SHA256=${GLM_ARCHIVE_SHA256}"
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(glm)

# RL core: environment, agent, and training loop. Pure C++ with no SDL dependency.
file(GLOB_RECURSE RL_SRC CONFIGURE_DEPENDS "src/rl/*.cpp")
add_library(rl_core STATIC ${RL_SRC})
target_include_directories(rl_core PUBLIC src)

# Reusable 2D engine layer copied from SDL3-2DGameTemplate.
file(GLOB_RECURSE ENGINE_SRC CONFIGURE_DEPENDS "src/engine/*.cpp")
add_library(rl_engine STATIC ${ENGINE_SRC})
target_include_directories(rl_engine PUBLIC src ${CMAKE_BINARY_DIR}/generated)
target_link_libraries(rl_engine PUBLIC SDL3::SDL3 glm::glm)

# Demo scene: renders the RL training process with the engine layer.
file(GLOB_RECURSE GAME_SRC CONFIGURE_DEPENDS "src/game/*.cpp")
add_library(rl_game STATIC ${GAME_SRC})
target_include_directories(rl_game PUBLIC src)
target_link_libraries(rl_game PUBLIC rl_engine rl_core)

add_executable(SDL3-RLDemo src/main.cpp src/Cli.cpp)
target_link_libraries(SDL3-RLDemo PRIVATE rl_game)

# Source files are UTF-8; MSVC needs the flag to read them correctly.
if (MSVC)
    target_compile_options(rl_core PRIVATE /utf-8)
    target_compile_options(rl_engine PRIVATE /utf-8)
    target_compile_options(rl_game PRIVATE /utf-8)
    target_compile_options(SDL3-RLDemo PRIVATE /utf-8)
endif()

if (BUILD_TESTING)
    add_executable(rl_tests
        tests/TestMain.cpp
        tests/TestMatrix.cpp
        tests/TestGridWorld.cpp
        tests/TestQLearning.cpp
        tests/TestTrainer.cpp
        tests/TestCli.cpp
        src/Cli.cpp
    )
    target_link_libraries(rl_tests PRIVATE rl_game)
    if (MSVC)
        target_compile_options(rl_tests PRIVATE /utf-8)
    endif()

    add_test(NAME rl_unit_tests COMMAND rl_tests)
    set_tests_properties(rl_unit_tests PROPERTIES TIMEOUT 120)
endif()
