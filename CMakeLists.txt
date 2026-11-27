cmake_minimum_required(VERSION 3.14)
project(StudentDatabase LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Core library: red-black tree + database
add_library(studentdb_core src/RBTree.cpp src/Database.cpp)
target_include_directories(studentdb_core PUBLIC src)

# Command-line program
add_executable(student_db src/main.cpp)
target_link_libraries(student_db PRIVATE studentdb_core)

# Tests
enable_testing()
add_executable(tests tests/test_rbtree.cpp)
target_link_libraries(tests PRIVATE studentdb_core)
add_test(NAME rbtree_and_database COMMAND tests)
