cmake_minimum_required(VERSION 3.12)
project(Practice3_PersistentList LANGUAGES CXX)

add_executable(practice3 main.cpp persistent_list.cpp persistent_list.hpp)
set_target_properties(practice3 PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)
if(MSVC)
    target_compile_options(practice3 PRIVATE /W4 /utf-8)
else()
    target_compile_options(practice3 PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_test(NAME practice3_demo COMMAND practice3)
