#include "order_pool.h"
#include "../vendor/Unity/src/unity.h"

static OrderPool* pool;

void setUp() {
    pool = order_pool_create();
}

void tearDown() {
    order_pool_destroy(pool);
    pool = NULL;
}

void test_acquired_order_has_an_id_that_resolves_to_it() {
    Order* order = order_pool_acquire(pool);

    TEST_ASSERT_NOT_NULL(order);
    TEST_ASSERT(order->id != ORDER_ID_NONE);
    TEST_ASSERT(order_pool_get(pool, order->id) == order);
}

void test_two_acquired_orders_have_distinct_ids() {
    Order* a = order_pool_acquire(pool);
    Order* b = order_pool_acquire(pool);

    TEST_ASSERT(a != b);
    TEST_ASSERT(a->id != b->id);
    TEST_ASSERT(order_pool_get(pool, a->id) == a);
    TEST_ASSERT(order_pool_get(pool, b->id) == b);
}

void test_no_order_id_never_resolves() {
    order_pool_acquire(pool);

    TEST_ASSERT_NULL(order_pool_get(pool, ORDER_ID_NONE));
}

void test_id_of_a_slot_never_handed_out_does_not_resolve() {
    Order* order = order_pool_acquire(pool);

    TEST_ASSERT_NULL(order_pool_get(pool, order->id + 1));
    TEST_ASSERT_NULL(order_pool_get(pool, UINT64_MAX));
}

void test_released_order_id_no_longer_resolves() {
    Order* order = order_pool_acquire(pool);
    const uint64_t id = order->id;

    order_pool_release(pool, order);

    TEST_ASSERT_NULL(order_pool_get(pool, id));
}

void test_reacquired_slot_gets_a_new_id_and_old_id_stays_dead() {
    Order* first = order_pool_acquire(pool);
    const uint64_t old_id = first->id;
    order_pool_release(pool, first);

    Order* second = order_pool_acquire(pool);

    TEST_ASSERT(second == first);
    TEST_ASSERT(second->id != old_id);
    TEST_ASSERT_NULL(order_pool_get(pool, old_id));
    TEST_ASSERT(order_pool_get(pool, second->id) == second);
}

void test_given_many_orders_pool_grows_without_moving_existing_ones() {
    enum { COUNT = 100000 };
    static Order* orders[COUNT];

    for (int i = 0; i < COUNT; i++) {
        orders[i] = order_pool_acquire(pool);
        TEST_ASSERT_NOT_NULL(orders[i]);
        orders[i]->quantity = (uint64_t)i + 1;
    }

    for (int i = 0; i < COUNT; i++) {
        TEST_ASSERT(order_pool_get(pool, orders[i]->id) == orders[i]);
        TEST_ASSERT(orders[i]->quantity == (uint64_t)i + 1);
    }
}

void test_given_many_releases_their_slots_are_reused_with_fresh_ids() {
    enum { COUNT = 10000 };
    static Order* orders[COUNT];
    static uint64_t old_ids[COUNT];

    for (int i = 0; i < COUNT; i++) {
        orders[i] = order_pool_acquire(pool);
        old_ids[i] = orders[i]->id;
    }
    for (int i = 0; i < COUNT; i++) order_pool_release(pool, orders[i]);

    for (int i = 0; i < COUNT; i++) {
        Order* reused = order_pool_acquire(pool);
        TEST_ASSERT(order_pool_get(pool, reused->id) == reused);
    }
    for (int i = 0; i < COUNT; i++) TEST_ASSERT_NULL(order_pool_get(pool, old_ids[i]));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_acquired_order_has_an_id_that_resolves_to_it);
    RUN_TEST(test_two_acquired_orders_have_distinct_ids);
    RUN_TEST(test_no_order_id_never_resolves);
    RUN_TEST(test_id_of_a_slot_never_handed_out_does_not_resolve);
    RUN_TEST(test_released_order_id_no_longer_resolves);
    RUN_TEST(test_reacquired_slot_gets_a_new_id_and_old_id_stays_dead);
    RUN_TEST(test_given_many_orders_pool_grows_without_moving_existing_ones);
    RUN_TEST(test_given_many_releases_their_slots_are_reused_with_fresh_ids);
    return UNITY_END();
}
