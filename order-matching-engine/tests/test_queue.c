#include "queue.h"
#include "../vendor/Unity/src/unity.h"

static Queue* queue;
static Order a, b, c;

void setUp() {
    queue = queue_create();
    a = (Order){ .quantity = 1 };
    b = (Order){ .quantity = 2 };
    c = (Order){ .quantity = 3 };
}

void tearDown() {
    queue_destroy(queue);
    queue = NULL;
}

void test_new_queue_is_empty_and_has_no_front() {
    TEST_ASSERT(queue_is_empty(queue));
    TEST_ASSERT_NULL(queue_front(queue));
}

void test_given_empty_queue_pushing_an_order_makes_it_the_front() {
    queue_push(queue, &a);

    TEST_ASSERT(!queue_is_empty(queue));
    TEST_ASSERT(queue_front(queue) == &a);
}

void test_unlinking_front_repeatedly_yields_orders_in_the_order_they_were_pushed() {
    queue_push(queue, &a);
    queue_push(queue, &b);
    queue_push(queue, &c);

    TEST_ASSERT(queue_front(queue) == &a);
    queue_unlink(queue, &a);
    TEST_ASSERT(queue_front(queue) == &b);
    queue_unlink(queue, &b);
    TEST_ASSERT(queue_front(queue) == &c);
    queue_unlink(queue, &c);
    TEST_ASSERT(queue_is_empty(queue));
}

void test_unlinking_only_order_empties_the_queue_and_it_accepts_new_orders() {
    queue_push(queue, &a);
    queue_unlink(queue, &a);

    TEST_ASSERT(queue_is_empty(queue));
    TEST_ASSERT_NULL(queue_front(queue));

    queue_push(queue, &b);

    TEST_ASSERT(queue_front(queue) == &b);
}

void test_unlinking_middle_order_keeps_fifo_order_of_the_rest() {
    queue_push(queue, &a);
    queue_push(queue, &b);
    queue_push(queue, &c);

    queue_unlink(queue, &b);

    TEST_ASSERT(queue_front(queue) == &a);
    queue_unlink(queue, &a);
    TEST_ASSERT(queue_front(queue) == &c);
    queue_unlink(queue, &c);
    TEST_ASSERT(queue_is_empty(queue));
}

void test_unlinking_back_order_then_pushing_appends_after_the_remaining_ones() {
    queue_push(queue, &a);
    queue_push(queue, &b);

    queue_unlink(queue, &b);
    queue_push(queue, &c);

    TEST_ASSERT(queue_front(queue) == &a);
    queue_unlink(queue, &a);
    TEST_ASSERT(queue_front(queue) == &c);
    queue_unlink(queue, &c);
    TEST_ASSERT(queue_is_empty(queue));
}

void test_given_many_orders_unlinking_every_other_one_keeps_fifo_order_of_the_rest() {
    enum { COUNT = 100000 };
    static Order orders[COUNT];

    for (int i = 0; i < COUNT; i++) queue_push(queue, &orders[i]);
    for (int i = 0; i < COUNT; i += 2) queue_unlink(queue, &orders[i]);

    for (int i = 1; i < COUNT; i += 2) {
        TEST_ASSERT(queue_front(queue) == &orders[i]);
        queue_unlink(queue, &orders[i]);
    }
    TEST_ASSERT(queue_is_empty(queue));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_new_queue_is_empty_and_has_no_front);
    RUN_TEST(test_given_empty_queue_pushing_an_order_makes_it_the_front);
    RUN_TEST(test_unlinking_front_repeatedly_yields_orders_in_the_order_they_were_pushed);
    RUN_TEST(test_unlinking_only_order_empties_the_queue_and_it_accepts_new_orders);
    RUN_TEST(test_unlinking_middle_order_keeps_fifo_order_of_the_rest);
    RUN_TEST(test_unlinking_back_order_then_pushing_appends_after_the_remaining_ones);
    RUN_TEST(test_given_many_orders_unlinking_every_other_one_keeps_fifo_order_of_the_rest);
    return UNITY_END();
}
