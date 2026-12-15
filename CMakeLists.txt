cmake_minimum_required(VERSION 3.16)
project(BoardGames LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

# games/ holds the framework and all game files, gui/ holds QtGames.cpp
file(GLOB SOURCES "games/*.cpp" "games/*.h" "gui/*.cpp" "gui/*.h")

# Skip the other programs that have their own main / WinMain
list(FILTER SOURCES EXCLUDE REGEX "/(main|XO-Windows|GuiMain)\\.cpp$")

# Lets #include "XO_Game.h" find files in both folders
include_directories(games gui)

# The source now contains emoji (UTF-8): make MSVC read the file as UTF-8
if(MSVC)
    add_compile_options(/utf-8)
endif()

qt_add_executable(BoardGames WIN32 ${SOURCES})
target_link_libraries(BoardGames PRIVATE Qt6::Widgets)

# The Word game reads dic.txt from the folder of the program
configure_file(games/dic.txt ${CMAKE_BINARY_DIR}/dic.txt COPYONLY)
