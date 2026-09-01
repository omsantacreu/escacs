cmake_minimum_required(VERSION 3.16)
project(chess C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(GAME_SOURCES
    src/main.c
    src/fer_desfer.c
    src/gen_movs.c
    src/posicio.c
    src/precalcul_movs.c
)

add_executable(chess ${GAME_SOURCES})

target_include_directories(chess PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/src
)

target_compile_options(chess PRIVATE -O2 -march=native -flto)
