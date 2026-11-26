cmake_minimum_required(VERSION 3.10)
project(mips-on-c VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CORE_SOURCES
    src/encoder.c
    src/executors.c
    src/instructions.c
    src/label.c
    src/memory.c
    src/parser.c
    src/register.c
    src/validator.c
)

add_library(mips_core STATIC ${CORE_SOURCES})
target_include_directories(mips_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

if(MSVC)
    target_compile_options(mips_core PRIVATE /W4)
else()
    target_compile_options(mips_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(mips_simulator src/main.c src/menu.c)
target_link_libraries(mips_simulator PRIVATE mips_core)

if(MSVC)
    target_compile_options(mips_simulator PRIVATE /W4)
else()
    target_compile_options(mips_simulator PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_executable(mips_tests tests/test_simulator.c)
target_link_libraries(mips_tests PRIVATE mips_core)
if(MSVC)
    target_compile_options(mips_tests PRIVATE /W4)
else()
    target_compile_options(mips_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME simulator_tests COMMAND mips_tests WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
