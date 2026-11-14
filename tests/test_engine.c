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
    TEST_ASSERT(best_buy(orderbook) == 0);
    TEST_ASSERT(best_sell(orderbook) == UINT64_MAX);
}

void test_calling_create_matches_returns_empty_matches_struct() {
    Matches* matches = create_matches();
    TEST_ASSERT_NOT_NULL(matches);
    free(matches);
}

void test_placing_order_with_quantity_zero_returns_order_failed_zero_quantity() {
    Matches* matches = create_matches();
    const OrderStatus status = place_order(orderbook, true, 10, 0, matches);
    TEST_ASSERT(status == FAILED_ZERO_QUANTITY);
    free(matches);
}

void test_placing_buy_order_in_empty_orderbook_saves_it_as_best_buy() {
    Matches* matches = create_matches();
    const OrderStatus status = place_order(orderbook, true, 10, 1, matches);
    TEST_ASSERT(status == ORDER_OK);
    TEST_ASSERT(best_buy(orderbook) == 10);
    free(matches);
}

void test_placing_sell_order_in_empty_orderbook_saves_it_as_best_sell() {
    Matches* matches = create_matches();
    const OrderStatus status = place_order(orderbook, false, 11, 1, matches);
    TEST_ASSERT(status == ORDER_OK);
    TEST_ASSERT(best_sell(orderbook) == 11);
    free(matches);
}

void test_placing_two_buy_orders_in_empty_orderbook_saves_highest_price_as_best_buy() {
    Matches* matches = create_matches();

    const OrderStatus s1 = place_order(orderbook, true, 11, 1, matches);
    const OrderStatus s2 = place_order(orderbook, true, 10, 1, matches);

    TEST_ASSERT(s1 == ORDER_OK && s2 == ORDER_OK);
    TEST_ASSERT(best_buy(orderbook) == 11);
    free(matches);
}

void test_placing_two_sell_orders_in_empty_orderbook_saves_lowest_price_as_best_sell() {
    Matches* matches = create_matches();

    const OrderStatus s1 = place_order(orderbook, false, 11, 1, matches);
    const OrderStatus s2 = place_order(orderbook, false, 10, 1, matches);

    TEST_ASSERT(s1 == ORDER_OK && s2 == ORDER_OK);
    TEST_ASSERT(best_sell(orderbook) == 10);
    free(matches);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_calling_orderbook_create_returns_empty_orderbook);
    RUN_TEST(test_calling_create_matches_returns_empty_matches_struct);
    RUN_TEST(test_placing_order_with_quantity_zero_returns_order_failed_zero_quantity);
    RUN_TEST(test_placing_buy_order_in_empty_orderbook_saves_it_as_best_buy);
    RUN_TEST(test_placing_sell_order_in_empty_orderbook_saves_it_as_best_sell);
    RUN_TEST(test_placing_two_buy_orders_in_empty_orderbook_saves_highest_price_as_best_buy);
    RUN_TEST(test_placing_two_sell_orders_in_empty_orderbook_saves_lowest_price_as_best_sell);
    return UNITY_END();
}
