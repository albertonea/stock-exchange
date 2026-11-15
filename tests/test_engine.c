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
    TEST_ASSERT(best_bid(orderbook) == 0);
    TEST_ASSERT(best_ask(orderbook) == UINT64_MAX);
}

void test_calling_create_matches_returns_empty_matches_struct() {
    Matches* matches = matches_create();
    TEST_ASSERT_NOT_NULL(matches);
    matches_destroy(matches);
}

void test_placing_order_with_quantity_zero_returns_order_failed_zero_quantity() {
    Matches* matches = matches_create();
    const OrderStatus status = place_order(orderbook, true, 10, 0, matches);
    TEST_ASSERT(status == FAILED_ZERO_QUANTITY);
    matches_destroy(matches);
}

void test_placing_order_with_price_greater_than_ten_thousand_returns_failed_price_too_far() {
    Matches* matches = matches_create();
    const OrderStatus status = place_order(orderbook, true, 10001, 1, matches);
    TEST_ASSERT(status == FAILED_PRICE_TOO_FAR);
    matches_destroy(matches);
}

void test_placing_buy_order_in_empty_orderbook_saves_it_as_best_buy() {
    Matches* matches = matches_create();
    const OrderStatus status = place_order(orderbook, true, 10, 1, matches);
    TEST_ASSERT(status == ORDER_OK);
    TEST_ASSERT(best_bid(orderbook) == 10);
    matches_destroy(matches);
}

void test_placing_sell_order_in_empty_orderbook_saves_it_as_best_sell() {
    Matches* matches = matches_create();
    const OrderStatus status = place_order(orderbook, false, 11, 1, matches);
    TEST_ASSERT(status == ORDER_OK);
    TEST_ASSERT(best_ask(orderbook) == 11);
    matches_destroy(matches);
}

void test_placing_two_buy_orders_in_empty_orderbook_saves_highest_price_as_best_buy() {
    Matches* matches = matches_create();

    const OrderStatus s1 = place_order(orderbook, true, 11, 1, matches);
    const OrderStatus s2 = place_order(orderbook, true, 10, 1, matches);

    TEST_ASSERT(s1 == ORDER_OK && s2 == ORDER_OK);
    TEST_ASSERT(best_bid(orderbook) == 11);
    matches_destroy(matches);
}

void test_placing_two_sell_orders_in_empty_orderbook_saves_lowest_price_as_best_sell() {
    Matches* matches = matches_create();

    const OrderStatus s1 = place_order(orderbook, false, 11, 1, matches);
    const OrderStatus s2 = place_order(orderbook, false, 10, 1, matches);

    TEST_ASSERT(s1 == ORDER_OK && s2 == ORDER_OK);
    TEST_ASSERT(best_ask(orderbook) == 10);
    matches_destroy(matches);
}

void test_given_resting_buy_a_sell_order_matches_it() {
    Matches* matches = matches_create();

    const OrderStatus s1 = place_order(orderbook, true, 10, 1, matches);
    const OrderStatus s2 = place_order(orderbook, false, 10, 1, matches);

    TEST_ASSERT(s1 == ORDER_OK && s2 == ORDER_OK);
    TEST_ASSERT(matches->count == 1);

    const Match* match = &matches->matched[0];
    TEST_ASSERT(match->price == 10);
    TEST_ASSERT(match->quantity == 1);

    matches_destroy(matches);
}

void test_given_resting_sell_a_buy_order_matches_it() {
    Matches* matches = matches_create();

    const OrderStatus s1 = place_order(orderbook, false, 10, 1, matches);
    const OrderStatus s2 = place_order(orderbook, true, 10, 1, matches);

    TEST_ASSERT(s1 == ORDER_OK && s2 == ORDER_OK);
    TEST_ASSERT(matches->count == 1);

    const Match* match = &matches->matched[0];
    TEST_ASSERT(match->price == 10);
    TEST_ASSERT(match->quantity == 1);

    matches_destroy(matches);
}

void test_given_orderbook_empty_after_matching_best_bid_and_ask_reset() {
    Matches* matches = matches_create();

    const OrderStatus s1 = place_order(orderbook, false, 10, 1, matches);
    const OrderStatus s2 = place_order(orderbook, true, 10, 1, matches);

    TEST_ASSERT(s1 == ORDER_OK && s2 == ORDER_OK);
    TEST_ASSERT(best_ask(orderbook) == UINT64_MAX);
    TEST_ASSERT(best_bid(orderbook) == 0);

    matches_destroy(matches);
}

void test_given_two_buys_in_orderbook_sell_order_matches_both_of_them() {
    Matches* matches = matches_create();

    const OrderStatus s1 = place_order(orderbook, true, 10, 1, matches);
    const OrderStatus s2 = place_order(orderbook, true, 11, 1, matches);
    const OrderStatus s3 = place_order(orderbook, false, 10, 2, matches);

    TEST_ASSERT(s1 == ORDER_OK && s2 == ORDER_OK && s3 == ORDER_OK);
    TEST_ASSERT(matches->count == 2);

    const Match* match = &matches->matched[0];
    TEST_ASSERT(match->price == 11);
    TEST_ASSERT(match->quantity == 1);

    const Match* match2 = &matches->matched[1];
    TEST_ASSERT(match2->price == 10);
    TEST_ASSERT(match2->quantity == 1);

    matches_destroy(matches);
}

void test_given_two_sells_in_orderbook_buy_order_matches_both_of_them() {
    Matches* matches = matches_create();

    const OrderStatus s1 = place_order(orderbook, false, 10, 1, matches);
    const OrderStatus s2 = place_order(orderbook, false, 11, 1, matches);
    const OrderStatus s3 = place_order(orderbook, true, 11, 2, matches);

    TEST_ASSERT(s1 == ORDER_OK && s2 == ORDER_OK && s3 == ORDER_OK);
    TEST_ASSERT(matches->count == 2);

    const Match* match = &matches->matched[0];
    TEST_ASSERT(match->price == 10);
    TEST_ASSERT(match->quantity == 1);

    const Match* match2 = &matches->matched[1];
    TEST_ASSERT(match2->price == 11);
    TEST_ASSERT(match2->quantity == 1);

    matches_destroy(matches);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_calling_orderbook_create_returns_empty_orderbook);
    RUN_TEST(test_calling_create_matches_returns_empty_matches_struct);
    RUN_TEST(test_placing_order_with_quantity_zero_returns_order_failed_zero_quantity);
    RUN_TEST(test_placing_order_with_price_greater_than_ten_thousand_returns_failed_price_too_far);
    RUN_TEST(test_placing_buy_order_in_empty_orderbook_saves_it_as_best_buy);
    RUN_TEST(test_placing_sell_order_in_empty_orderbook_saves_it_as_best_sell);
    RUN_TEST(test_placing_two_buy_orders_in_empty_orderbook_saves_highest_price_as_best_buy);
    RUN_TEST(test_placing_two_sell_orders_in_empty_orderbook_saves_lowest_price_as_best_sell);
    RUN_TEST(test_given_resting_buy_a_sell_order_matches_it);
    RUN_TEST(test_given_resting_sell_a_buy_order_matches_it);
    RUN_TEST(test_given_orderbook_empty_after_matching_best_bid_and_ask_reset);
    RUN_TEST(test_given_two_buys_in_orderbook_sell_order_matches_both_of_them);
    RUN_TEST(test_given_two_sells_in_orderbook_buy_order_matches_both_of_them);
    return UNITY_END();
}
