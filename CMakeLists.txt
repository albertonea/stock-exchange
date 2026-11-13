cmake_minimum_required(VERSION 4.1)
project(order_matching_engine C)

set(CMAKE_C_STANDARD 11)

enable_testing()
add_subdirectory(vendor/Unity)

add_executable(test_engine tests/test_engine.c src/engine.c)
target_include_directories(test_engine PRIVATE src)
target_link_libraries(test_engine PRIVATE unity::framework)

add_test(NAME test_engine COMMAND test_engine)

add_executable(order_matching_engine
        src/engine.c
        src/engine.h
        src/main.c)

