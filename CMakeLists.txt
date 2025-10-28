cmake_minimum_required(VERSION 3.16)
project(sdg8_codegen C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_library(sdg8 STATIC
    src/sdg8_asm.c
    src/sdg8_codegen.c
)

target_include_directories(sdg8 PUBLIC include)

add_executable(sdg8c src/main.c)
target_link_libraries(sdg8c PRIVATE sdg8)

enable_testing()
add_test(NAME assemble_sample
         COMMAND sdg8c ${CMAKE_CURRENT_SOURCE_DIR}/tests/sample.s -o ${CMAKE_CURRENT_BINARY_DIR}/sample.bin)
