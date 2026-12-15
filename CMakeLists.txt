cmake_minimum_required(VERSION 4.1)
project(order_matching_engine C)

set(CMAKE_C_STANDARD 11)

enable_testing()
add_subdirectory(vendor/Unity)

add_executable(test_engine tests/test_engine.c src/engine.c src/queue.c src/order_pool.c)
target_include_directories(test_engine PRIVATE src)
target_link_libraries(test_engine PRIVATE unity::framework)

add_test(NAME test_engine COMMAND test_engine)

add_executable(test_queue tests/test_queue.c src/queue.c)
target_include_directories(test_queue PRIVATE src)
target_link_libraries(test_queue PRIVATE unity::framework)

add_test(NAME test_queue COMMAND test_queue)

add_executable(test_order_pool tests/test_order_pool.c src/order_pool.c)
target_include_directories(test_order_pool PRIVATE src)
target_link_libraries(test_order_pool PRIVATE unity::framework)

add_test(NAME test_order_pool COMMAND test_order_pool)

add_executable(order_matching_engine
        src/engine.c
        src/engine.h
        src/main.c
        src/queue.c
        src/queue.h
        src/order_pool.c
        src/order_pool.h)

add_library(engine SHARED src/engine.c src/queue.c src/order_pool.c)
target_include_directories(engine PUBLIC src)
