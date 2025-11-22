cmake_minimum_required(VERSION 3.10)
project(async_echo_server LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra -Wpedantic -Werror)

add_executable(async_echo_server
    src/main.cpp
    src/server.cpp
    src/command_handler.cpp
    src/utils.cpp
    src/env.cpp
)

target_include_directories(async_echo_server
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)
