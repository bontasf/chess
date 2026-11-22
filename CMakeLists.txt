# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.20)
project(Chess LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Lets the code include files as "core/Board.h", "ui/BoardView.h", ...
include_directories(src)

if(MSVC)
    add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/W4>)
else()
    add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-Wall> $<$<COMPILE_LANGUAGE:CXX>:-Wextra>)
    # Put the C++ runtime inside the .exe, so it runs on computers without MinGW.
    add_link_options(-static)
endif()

# The chess rules. Used by the game, the server and the tests.
add_library(chess_core STATIC
    src/core/Move.cpp
    src/core/Pieces.cpp
    src/core/Board.cpp
    src/core/Game.cpp
)

# The server (a console program).
add_executable(chess_server
    src/server/main.cpp
    src/server/Server.cpp
    src/net/Connection.cpp
)
target_link_libraries(chess_server chess_core ws2_32)

# The tests.
enable_testing()
add_executable(chess_tests tests/tests.cpp)
target_link_libraries(chess_tests chess_core)
add_test(NAME chess_tests COMMAND chess_tests)
