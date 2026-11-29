//
// Created by Albert Onea on 16/11/2026.
//

#include "queue.h"
#include "../vendor/Unity/src/unity.h"

static Queue* queue;

void setUp() {
    queue = queue_create();
}

void tearDown() {
    queue_destroy(queue);
    queue = NULL;
}

void test_new_queue_is_empty() {
    TEST_ASSERT(queue_is_empty(queue));
}

void test_given_empty_queue_pushing_an_item_makes_it_not_empty() {
    const bool pushed = queue_push(queue, 5);

    TEST_ASSERT(pushed);
    TEST_ASSERT(!queue_is_empty(queue));
}

void test_peeking_returns_front_item_without_removing_it() {
    queue_push(queue, 5);

    TEST_ASSERT(queue_peek(queue) == 5);
    TEST_ASSERT(queue_peek(queue) == 5);
    TEST_ASSERT(!queue_is_empty(queue));
}

void test_popping_returns_items_in_the_order_they_were_pushed() {
    queue_push(queue, 1);
    queue_push(queue, 2);
    queue_push(queue, 3);

    TEST_ASSERT(queue_pop(queue) == 1);
    TEST_ASSERT(queue_pop(queue) == 2);
    TEST_ASSERT(queue_pop(queue) == 3);
}

void test_given_last_item_popped_queue_is_empty_and_accepts_new_items() {
    queue_push(queue, 1);
    queue_pop(queue);

    TEST_ASSERT(queue_is_empty(queue));

    queue_push(queue, 2);

    TEST_ASSERT(!queue_is_empty(queue));
    TEST_ASSERT(queue_peek(queue) == 2);
}

void test_peeking_or_popping_empty_queue_returns_zero() {
    TEST_ASSERT(queue_peek(queue) == 0);
    TEST_ASSERT(queue_pop(queue) == 0);
    TEST_ASSERT(queue_is_empty(queue));
}

void test_given_many_items_pushed_queue_grows_and_keeps_fifo_order() {
    const uint64_t count = 100000;

    for (uint64_t i = 1; i <= count; i++) {
        TEST_ASSERT(queue_push(queue, i));
    }

    for (uint64_t i = 1; i <= count; i++) {
        TEST_ASSERT(queue_pop(queue) == i);
    }

    TEST_ASSERT(queue_is_empty(queue));
}

void test_reducing_front_item_lowers_its_quantity_and_keeps_it_at_the_front() {
    queue_push(queue, 5);
    queue_push(queue, 7);

    queue_reduce_front(queue, 2);

    TEST_ASSERT(queue_peek(queue) == 3);
    TEST_ASSERT(queue_pop(queue) == 3);
    TEST_ASSERT(queue_pop(queue) == 7);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_new_queue_is_empty);
    RUN_TEST(test_given_empty_queue_pushing_an_item_makes_it_not_empty);
    RUN_TEST(test_peeking_returns_front_item_without_removing_it);
    RUN_TEST(test_popping_returns_items_in_the_order_they_were_pushed);
    RUN_TEST(test_given_last_item_popped_queue_is_empty_and_accepts_new_items);
    RUN_TEST(test_peeking_or_popping_empty_queue_returns_zero);
    RUN_TEST(test_given_many_items_pushed_queue_grows_and_keeps_fifo_order);
    RUN_TEST(test_reducing_front_item_lowers_its_quantity_and_keeps_it_at_the_front);
    return UNITY_END();
}
