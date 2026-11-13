//
// Created by Albert Onea on 13/11/2026.
//

#include "../vendor/Unity/src/unity.h"
#include <engine.h>
#include <stdlib.h>

static Orderbook* orderbook;

void setUp() {
    orderbook = orderbook_create();
}

void tearDown() {
    orderbook_destroy(orderbook);
    orderbook = NULL;
}

void test_calling_orderbook_create_returns_empty_orderbook() {
    TEST_ASSERT_NOT_NULL(orderbook);
}

void test_placing_order_with_quantity_zero_returns_null() {
    Matches* matches = place_order(orderbook, true, 10, 0);
    TEST_ASSERT_NULL(matches);
    free(matches);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_calling_orderbook_create_returns_empty_orderbook);
    RUN_TEST(test_placing_order_with_quantity_zero_returns_null);
    return UNITY_END();
}
