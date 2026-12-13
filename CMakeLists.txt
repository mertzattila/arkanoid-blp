cmake_minimum_required(VERSION 3.22)

project(arkanoid C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# fejlecek helye
include_directories(include)

# POSIX + Linux kiterjesztesek (clock_gettime, sigaction, getopt, termios2) szigoru C11 mellett is
add_compile_definitions(_DEFAULT_SOURCE)

# forditasi figyelmeztetesek bekapcsolasa (tiszta kod)
add_compile_options(-Wall -Wextra)

add_executable(arkanoid
    src/main.c
    src/config.c
    src/game.c
    src/render.c
    src/serial.c
    src/scoreboard.c
)
