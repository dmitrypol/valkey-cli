cmake_minimum_required(VERSION 3.16)
project(valkey-cli LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(valkey-cli
    src/main.c
    src/connection.c
    src/resp.c
    src/trace.c)
target_compile_options(valkey-cli PRIVATE -Wall -Wextra)
add_custom_command(TARGET valkey-cli POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:valkey-cli> ${CMAKE_SOURCE_DIR}/valkey-cli)
