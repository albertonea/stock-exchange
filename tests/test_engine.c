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

void test_given_two_sells_at_same_price_and_buy_order_is_placed_two_matches_are_emited() {
    Matches* matches = matches_create();

    const OrderStatus s1 = place_order(orderbook, false, 10, 1, matches);
    const OrderStatus s2 = place_order(orderbook, false, 10, 1, matches);
    const OrderStatus s3 = place_order(orderbook, true, 10, 2, matches);

    TEST_ASSERT(s1 == ORDER_OK && s2 == ORDER_OK && s3 == ORDER_OK);
    TEST_ASSERT(matches->count == 2);

    const Match* match = &matches->matched[0];
    TEST_ASSERT(match->price == 10);
    TEST_ASSERT(match->quantity == 1);

    const Match* match2 = &matches->matched[1];
    TEST_ASSERT(match2->price == 10);
    TEST_ASSERT(match2->quantity == 1);

    matches_destroy(matches);
}

void test_given_two_sells_at_same_price_the_earlier_one_is_filled_first() {
    Matches* matches = matches_create();

    const OrderStatus s1 = place_order(orderbook, false, 10, 1, matches);
    const OrderStatus s2 = place_order(orderbook, false, 10, 2, matches);
    const OrderStatus s3 = place_order(orderbook, true, 10, 3, matches);

    TEST_ASSERT(s1 == ORDER_OK && s2 == ORDER_OK && s3 == ORDER_OK);
    TEST_ASSERT(matches->count == 2);
    TEST_ASSERT(matches->matched[0].quantity == 1);
    TEST_ASSERT(matches->matched[1].quantity == 2);

    matches_destroy(matches);
}

void test_given_resting_sell_partially_filled_its_remainder_stays_in_the_book() {
    Matches* matches = matches_create();

    place_order(orderbook, false, 10, 3, matches);
    place_order(orderbook, true, 10, 1, matches);

    TEST_ASSERT(matches->count == 1);
    TEST_ASSERT(matches->matched[0].quantity == 1);
    TEST_ASSERT(best_ask(orderbook) == 10);

    place_order(orderbook, true, 10, 2, matches);

    TEST_ASSERT(matches->count == 2);
    TEST_ASSERT(matches->matched[1].price == 10);
    TEST_ASSERT(matches->matched[1].quantity == 2);
    TEST_ASSERT(best_ask(orderbook) == UINT64_MAX);

    matches_destroy(matches);
}

void test_given_buy_larger_than_resting_sell_its_remainder_rests_as_best_bid() {
    Matches* matches = matches_create();

    place_order(orderbook, false, 10, 1, matches);
    const OrderStatus status = place_order(orderbook, true, 10, 3, matches);

    TEST_ASSERT(status == ORDER_OK);
    TEST_ASSERT(matches->count == 1);
    TEST_ASSERT(matches->matched[0].quantity == 1);
    TEST_ASSERT(best_ask(orderbook) == UINT64_MAX);
    TEST_ASSERT(best_bid(orderbook) == 10);

    matches_destroy(matches);
}

void test_placing_market_order_with_quantity_zero_returns_failed_zero_quantity() {
    Matches* matches = matches_create();
    const OrderStatus status = place_market_order(orderbook, true, 0, matches);
    TEST_ASSERT(status == FAILED_ZERO_QUANTITY);
    matches_destroy(matches);
}

void test_placing_market_buy_in_empty_orderbook_returns_failed_no_liquidity() {
    Matches* matches = matches_create();
    const OrderStatus status = place_market_order(orderbook, true, 1, matches);

    TEST_ASSERT(status == FAILED_NO_LIQUIDITY);
    TEST_ASSERT(matches->count == 0);
    TEST_ASSERT(best_bid(orderbook) == 0);

    matches_destroy(matches);
}

void test_given_resting_sell_a_market_buy_matches_it_at_the_sell_price() {
    Matches* matches = matches_create();

    place_order(orderbook, false, 9000, 1, matches);
    const OrderStatus status = place_market_order(orderbook, true, 1, matches);

    TEST_ASSERT(status == ORDER_OK);
    TEST_ASSERT(matches->count == 1);
    TEST_ASSERT(matches->matched[0].price == 9000);
    TEST_ASSERT(matches->matched[0].quantity == 1);
    TEST_ASSERT(best_ask(orderbook) == UINT64_MAX);

    matches_destroy(matches);
}

void test_given_resting_buy_a_market_sell_matches_it_at_the_buy_price() {
    Matches* matches = matches_create();

    place_order(orderbook, true, 5, 1, matches);
    const OrderStatus status = place_market_order(orderbook, false, 1, matches);

    TEST_ASSERT(status == ORDER_OK);
    TEST_ASSERT(matches->count == 1);
    TEST_ASSERT(matches->matched[0].price == 5);
    TEST_ASSERT(matches->matched[0].quantity == 1);
    TEST_ASSERT(best_bid(orderbook) == 0);

    matches_destroy(matches);
}

void test_market_buy_sweeps_sells_best_price_first_then_oldest_first() {
    Matches* matches = matches_create();

    place_order(orderbook, false, 10, 1, matches);
    place_order(orderbook, false, 12, 1, matches);
    place_order(orderbook, false, 10, 2, matches);
    const OrderStatus status = place_market_order(orderbook, true, 4, matches);

    TEST_ASSERT(status == ORDER_OK);
    TEST_ASSERT(matches->count == 3);
    TEST_ASSERT(matches->matched[0].price == 10 && matches->matched[0].quantity == 1);
    TEST_ASSERT(matches->matched[1].price == 10 && matches->matched[1].quantity == 2);
    TEST_ASSERT(matches->matched[2].price == 12 && matches->matched[2].quantity == 1);
    TEST_ASSERT(best_ask(orderbook) == UINT64_MAX);

    matches_destroy(matches);
}

void test_given_market_buy_larger_than_book_its_remainder_does_not_rest() {
    Matches* matches = matches_create();

    place_order(orderbook, false, 10, 1, matches);
    const OrderStatus status = place_market_order(orderbook, true, 3, matches);

    TEST_ASSERT(status == ORDER_OK);
    TEST_ASSERT(matches->count == 1);
    TEST_ASSERT(matches->matched[0].quantity == 1);
    TEST_ASSERT(best_ask(orderbook) == UINT64_MAX);
    TEST_ASSERT(best_bid(orderbook) == 0);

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
    RUN_TEST(test_given_two_sells_at_same_price_and_buy_order_is_placed_two_matches_are_emited);
    RUN_TEST(test_given_two_sells_at_same_price_the_earlier_one_is_filled_first);
    RUN_TEST(test_given_resting_sell_partially_filled_its_remainder_stays_in_the_book);
    RUN_TEST(test_given_buy_larger_than_resting_sell_its_remainder_rests_as_best_bid);
    RUN_TEST(test_placing_market_order_with_quantity_zero_returns_failed_zero_quantity);
    RUN_TEST(test_placing_market_buy_in_empty_orderbook_returns_failed_no_liquidity);
    RUN_TEST(test_given_resting_sell_a_market_buy_matches_it_at_the_sell_price);
    RUN_TEST(test_given_resting_buy_a_market_sell_matches_it_at_the_buy_price);
    RUN_TEST(test_market_buy_sweeps_sells_best_price_first_then_oldest_first);
    RUN_TEST(test_given_market_buy_larger_than_book_its_remainder_does_not_rest);
    return UNITY_END();
}
