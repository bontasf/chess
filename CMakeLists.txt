# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.20)
project(Chess LANGUAGES CXX RC)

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

# The game (a Windows program with a window).
add_executable(chess WIN32
    src/main.cpp
    src/net/Connection.cpp
    src/ui/MainWindow.cpp
    src/ui/BoardView.cpp
    src/ui/SidePanel.cpp
    src/ui/OnlineDialog.cpp
    src/ui/resources.rc
)
target_link_libraries(chess chess_core ws2_32 gdiplus)

# The piece pictures are loaded from a "pieces" folder next to chess.exe.
add_custom_command(TARGET chess POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets/pieces/cburnett" "$<TARGET_FILE_DIR:chess>/pieces"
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
