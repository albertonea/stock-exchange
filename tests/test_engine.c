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
    const OrderStatus status = place_order(orderbook, true, 10, 0, matches, NULL);
    TEST_ASSERT(status == FAILED_ZERO_QUANTITY);
    matches_destroy(matches);
}

void test_placing_order_with_price_greater_than_ten_thousand_returns_failed_price_too_far() {
    Matches* matches = matches_create();
    const OrderStatus status = place_order(orderbook, true, 10001, 1, matches, NULL);
    TEST_ASSERT(status == FAILED_PRICE_TOO_FAR);
    matches_destroy(matches);
}

void test_placing_buy_order_in_empty_orderbook_saves_it_as_best_buy() {
    Matches* matches = matches_create();
    const OrderStatus status = place_order(orderbook, true, 10, 1, matches, NULL);
    TEST_ASSERT(status == ORDER_OK);
    TEST_ASSERT(best_bid(orderbook) == 10);
    matches_destroy(matches);
}

void test_placing_sell_order_in_empty_orderbook_saves_it_as_best_sell() {
    Matches* matches = matches_create();
    const OrderStatus status = place_order(orderbook, false, 11, 1, matches, NULL);
    TEST_ASSERT(status == ORDER_OK);
    TEST_ASSERT(best_ask(orderbook) == 11);
    matches_destroy(matches);
}

void test_placing_two_buy_orders_in_empty_orderbook_saves_highest_price_as_best_buy() {
    Matches* matches = matches_create();

    const OrderStatus s1 = place_order(orderbook, true, 11, 1, matches, NULL);
    const OrderStatus s2 = place_order(orderbook, true, 10, 1, matches, NULL);

    TEST_ASSERT(s1 == ORDER_OK && s2 == ORDER_OK);
    TEST_ASSERT(best_bid(orderbook) == 11);
    matches_destroy(matches);
}

void test_placing_two_sell_orders_in_empty_orderbook_saves_lowest_price_as_best_sell() {
    Matches* matches = matches_create();

    const OrderStatus s1 = place_order(orderbook, false, 11, 1, matches, NULL);
    const OrderStatus s2 = place_order(orderbook, false, 10, 1, matches, NULL);

    TEST_ASSERT(s1 == ORDER_OK && s2 == ORDER_OK);
    TEST_ASSERT(best_ask(orderbook) == 10);
    matches_destroy(matches);
}

void test_given_resting_buy_a_sell_order_matches_it() {
    Matches* matches = matches_create();

    const OrderStatus s1 = place_order(orderbook, true, 10, 1, matches, NULL);
    const OrderStatus s2 = place_order(orderbook, false, 10, 1, matches, NULL);

    TEST_ASSERT(s1 == ORDER_OK && s2 == ORDER_OK);
    TEST_ASSERT(matches->count == 1);

    const Match* match = &matches->matched[0];
    TEST_ASSERT(match->price == 10);
    TEST_ASSERT(match->quantity == 1);

    matches_destroy(matches);
}

void test_given_resting_sell_a_buy_order_matches_it() {
    Matches* matches = matches_create();

    const OrderStatus s1 = place_order(orderbook, false, 10, 1, matches, NULL);
    const OrderStatus s2 = place_order(orderbook, true, 10, 1, matches, NULL);

    TEST_ASSERT(s1 == ORDER_OK && s2 == ORDER_OK);
    TEST_ASSERT(matches->count == 1);

    const Match* match = &matches->matched[0];
    TEST_ASSERT(match->price == 10);
    TEST_ASSERT(match->quantity == 1);

    matches_destroy(matches);
}

void test_given_orderbook_empty_after_matching_best_bid_and_ask_reset() {
    Matches* matches = matches_create();

    const OrderStatus s1 = place_order(orderbook, false, 10, 1, matches, NULL);
    const OrderStatus s2 = place_order(orderbook, true, 10, 1, matches, NULL);

    TEST_ASSERT(s1 == ORDER_OK && s2 == ORDER_OK);
    TEST_ASSERT(best_ask(orderbook) == UINT64_MAX);
    TEST_ASSERT(best_bid(orderbook) == 0);

    matches_destroy(matches);
}

void test_given_two_buys_in_orderbook_sell_order_matches_both_of_them() {
    Matches* matches = matches_create();

    const OrderStatus s1 = place_order(orderbook, true, 10, 1, matches, NULL);
    const OrderStatus s2 = place_order(orderbook, true, 11, 1, matches, NULL);
    const OrderStatus s3 = place_order(orderbook, false, 10, 2, matches, NULL);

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

    const OrderStatus s1 = place_order(orderbook, false, 10, 1, matches, NULL);
    const OrderStatus s2 = place_order(orderbook, false, 11, 1, matches, NULL);
    const OrderStatus s3 = place_order(orderbook, true, 11, 2, matches, NULL);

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

    const OrderStatus s1 = place_order(orderbook, false, 10, 1, matches, NULL);
    const OrderStatus s2 = place_order(orderbook, false, 10, 1, matches, NULL);
    const OrderStatus s3 = place_order(orderbook, true, 10, 2, matches, NULL);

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

    const OrderStatus s1 = place_order(orderbook, false, 10, 1, matches, NULL);
    const OrderStatus s2 = place_order(orderbook, false, 10, 2, matches, NULL);
    const OrderStatus s3 = place_order(orderbook, true, 10, 3, matches, NULL);

    TEST_ASSERT(s1 == ORDER_OK && s2 == ORDER_OK && s3 == ORDER_OK);
    TEST_ASSERT(matches->count == 2);
    TEST_ASSERT(matches->matched[0].quantity == 1);
    TEST_ASSERT(matches->matched[1].quantity == 2);

    matches_destroy(matches);
}

void test_given_resting_sell_partially_filled_its_remainder_stays_in_the_book() {
    Matches* matches = matches_create();

    place_order(orderbook, false, 10, 3, matches, NULL);
    place_order(orderbook, true, 10, 1, matches, NULL);

    TEST_ASSERT(matches->count == 1);
    TEST_ASSERT(matches->matched[0].quantity == 1);
    TEST_ASSERT(best_ask(orderbook) == 10);

    place_order(orderbook, true, 10, 2, matches, NULL);

    TEST_ASSERT(matches->count == 2);
    TEST_ASSERT(matches->matched[1].price == 10);
    TEST_ASSERT(matches->matched[1].quantity == 2);
    TEST_ASSERT(best_ask(orderbook) == UINT64_MAX);

    matches_destroy(matches);
}

void test_given_buy_larger_than_resting_sell_its_remainder_rests_as_best_bid() {
    Matches* matches = matches_create();

    place_order(orderbook, false, 10, 1, matches, NULL);
    const OrderStatus status = place_order(orderbook, true, 10, 3, matches, NULL);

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

    place_order(orderbook, false, 9000, 1, matches, NULL);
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

    place_order(orderbook, true, 5, 1, matches, NULL);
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

    place_order(orderbook, false, 10, 1, matches, NULL);
    place_order(orderbook, false, 12, 1, matches, NULL);
    place_order(orderbook, false, 10, 2, matches, NULL);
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

    place_order(orderbook, false, 10, 1, matches, NULL);
    const OrderStatus status = place_market_order(orderbook, true, 3, matches);

    TEST_ASSERT(status == ORDER_OK);
    TEST_ASSERT(matches->count == 1);
    TEST_ASSERT(matches->matched[0].quantity == 1);
    TEST_ASSERT(best_ask(orderbook) == UINT64_MAX);
    TEST_ASSERT(best_bid(orderbook) == 0);

    matches_destroy(matches);
}

void test_resting_order_is_given_an_id() {
    Matches* matches = matches_create();
    uint64_t id = ORDER_ID_NONE;

    place_order(orderbook, true, 10, 1, matches, &id);

    TEST_ASSERT(id != ORDER_ID_NONE);

    matches_destroy(matches);
}

void test_two_resting_orders_are_given_distinct_ids() {
    Matches* matches = matches_create();
    uint64_t first, second;

    place_order(orderbook, true, 10, 1, matches, &first);
    place_order(orderbook, true, 10, 1, matches, &second);

    TEST_ASSERT(first != second);

    matches_destroy(matches);
}

void test_fully_filled_order_is_given_no_id() {
    Matches* matches = matches_create();
    uint64_t id = 123;

    place_order(orderbook, false, 10, 1, matches, NULL);
    place_order(orderbook, true, 10, 1, matches, &id);

    TEST_ASSERT(id == ORDER_ID_NONE);

    matches_destroy(matches);
}

void test_rejected_order_is_given_no_id() {
    Matches* matches = matches_create();
    uint64_t id = 123;

    place_order(orderbook, true, 10, 0, matches, &id);

    TEST_ASSERT(id == ORDER_ID_NONE);

    matches_destroy(matches);
}

void test_cancelling_only_resting_bid_resets_best_bid() {
    Matches* matches = matches_create();
    uint64_t id;

    place_order(orderbook, true, 10, 1, matches, &id);

    TEST_ASSERT(cancel_order(orderbook, id) == ORDER_OK);
    TEST_ASSERT(best_bid(orderbook) == 0);

    matches_destroy(matches);
}

void test_cancelling_only_resting_ask_resets_best_ask() {
    Matches* matches = matches_create();
    uint64_t id;

    place_order(orderbook, false, 10, 1, matches, &id);

    TEST_ASSERT(cancel_order(orderbook, id) == ORDER_OK);
    TEST_ASSERT(best_ask(orderbook) == UINT64_MAX);

    matches_destroy(matches);
}

void test_cancelling_best_bid_moves_best_bid_to_next_level() {
    Matches* matches = matches_create();
    uint64_t best;

    place_order(orderbook, true, 8, 1, matches, NULL);
    place_order(orderbook, true, 10, 1, matches, &best);
    cancel_order(orderbook, best);

    TEST_ASSERT(best_bid(orderbook) == 8);

    matches_destroy(matches);
}

void test_cancelling_best_ask_moves_best_ask_to_next_level() {
    Matches* matches = matches_create();
    uint64_t best;

    place_order(orderbook, false, 12, 1, matches, NULL);
    place_order(orderbook, false, 10, 1, matches, &best);
    cancel_order(orderbook, best);

    TEST_ASSERT(best_ask(orderbook) == 12);

    matches_destroy(matches);
}

void test_cancelling_order_behind_the_best_level_keeps_best_price() {
    Matches* matches = matches_create();
    uint64_t behind;

    place_order(orderbook, true, 8, 1, matches, &behind);
    place_order(orderbook, true, 10, 1, matches, NULL);
    cancel_order(orderbook, behind);

    TEST_ASSERT(best_bid(orderbook) == 10);

    matches_destroy(matches);
}

void test_cancelled_order_is_skipped_by_incoming_orders_at_the_same_price() {
    Matches* matches = matches_create();
    uint64_t middle;

    place_order(orderbook, false, 10, 1, matches, NULL);
    place_order(orderbook, false, 10, 2, matches, &middle);
    place_order(orderbook, false, 10, 3, matches, NULL);
    cancel_order(orderbook, middle);

    TEST_ASSERT(best_ask(orderbook) == 10);

    place_order(orderbook, true, 10, 4, matches, NULL);

    TEST_ASSERT(matches->count == 2);
    TEST_ASSERT(matches->matched[0].quantity == 1);
    TEST_ASSERT(matches->matched[1].quantity == 3);
    TEST_ASSERT(best_ask(orderbook) == UINT64_MAX);

    matches_destroy(matches);
}

void test_cancelling_partially_filled_order_removes_its_remainder() {
    Matches* matches = matches_create();
    uint64_t id;

    place_order(orderbook, false, 10, 3, matches, &id);
    place_order(orderbook, true, 10, 1, matches, NULL);

    TEST_ASSERT(cancel_order(orderbook, id) == ORDER_OK);
    TEST_ASSERT(best_ask(orderbook) == UINT64_MAX);

    matches_destroy(matches);
}

void test_remainder_of_partially_filled_incoming_order_can_be_cancelled() {
    Matches* matches = matches_create();
    uint64_t id;

    place_order(orderbook, false, 10, 1, matches, NULL);
    place_order(orderbook, true, 10, 3, matches, &id);

    TEST_ASSERT(best_bid(orderbook) == 10);
    TEST_ASSERT(cancel_order(orderbook, id) == ORDER_OK);
    TEST_ASSERT(best_bid(orderbook) == 0);

    matches_destroy(matches);
}

void test_cancelling_unknown_order_returns_failed_order_not_found() {
    Matches* matches = matches_create();
    uint64_t id;

    place_order(orderbook, true, 10, 1, matches, &id);

    TEST_ASSERT(cancel_order(orderbook, ORDER_ID_NONE) == FAILED_ORDER_NOT_FOUND);
    TEST_ASSERT(cancel_order(orderbook, id + 1) == FAILED_ORDER_NOT_FOUND);
    TEST_ASSERT(cancel_order(orderbook, UINT64_MAX) == FAILED_ORDER_NOT_FOUND);
    TEST_ASSERT(best_bid(orderbook) == 10);

    matches_destroy(matches);
}

void test_cancelling_fully_filled_order_returns_failed_order_not_found() {
    Matches* matches = matches_create();
    uint64_t id;

    place_order(orderbook, false, 10, 1, matches, &id);
    place_order(orderbook, true, 10, 1, matches, NULL);

    TEST_ASSERT(cancel_order(orderbook, id) == FAILED_ORDER_NOT_FOUND);

    matches_destroy(matches);
}

void test_cancelling_same_order_twice_fails_the_second_time() {
    Matches* matches = matches_create();
    uint64_t id;

    place_order(orderbook, true, 10, 1, matches, &id);

    TEST_ASSERT(cancel_order(orderbook, id) == ORDER_OK);
    TEST_ASSERT(cancel_order(orderbook, id) == FAILED_ORDER_NOT_FOUND);

    matches_destroy(matches);
}

void test_stale_id_does_not_cancel_a_newer_order() {
    Matches* matches = matches_create();
    uint64_t old_id, new_id;

    place_order(orderbook, true, 10, 1, matches, &old_id);
    cancel_order(orderbook, old_id);
    place_order(orderbook, false, 20, 1, matches, &new_id);

    TEST_ASSERT(cancel_order(orderbook, old_id) == FAILED_ORDER_NOT_FOUND);
    TEST_ASSERT(best_ask(orderbook) == 20);
    TEST_ASSERT(cancel_order(orderbook, new_id) == ORDER_OK);

    matches_destroy(matches);
}

void test_stale_id_of_a_filled_order_does_not_cancel_a_newer_order() {
    Matches* matches = matches_create();
    uint64_t old_id, new_id;

    place_order(orderbook, false, 10, 1, matches, &old_id);
    place_order(orderbook, true, 10, 1, matches, NULL);
    place_order(orderbook, false, 10, 1, matches, &new_id);

    TEST_ASSERT(cancel_order(orderbook, old_id) == FAILED_ORDER_NOT_FOUND);
    TEST_ASSERT(best_ask(orderbook) == 10);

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
    RUN_TEST(test_resting_order_is_given_an_id);
    RUN_TEST(test_two_resting_orders_are_given_distinct_ids);
    RUN_TEST(test_fully_filled_order_is_given_no_id);
    RUN_TEST(test_rejected_order_is_given_no_id);
    RUN_TEST(test_cancelling_only_resting_bid_resets_best_bid);
    RUN_TEST(test_cancelling_only_resting_ask_resets_best_ask);
    RUN_TEST(test_cancelling_best_bid_moves_best_bid_to_next_level);
    RUN_TEST(test_cancelling_best_ask_moves_best_ask_to_next_level);
    RUN_TEST(test_cancelling_order_behind_the_best_level_keeps_best_price);
    RUN_TEST(test_cancelled_order_is_skipped_by_incoming_orders_at_the_same_price);
    RUN_TEST(test_cancelling_partially_filled_order_removes_its_remainder);
    RUN_TEST(test_remainder_of_partially_filled_incoming_order_can_be_cancelled);
    RUN_TEST(test_cancelling_unknown_order_returns_failed_order_not_found);
    RUN_TEST(test_cancelling_fully_filled_order_returns_failed_order_not_found);
    RUN_TEST(test_cancelling_same_order_twice_fails_the_second_time);
    RUN_TEST(test_stale_id_does_not_cancel_a_newer_order);
    RUN_TEST(test_stale_id_of_a_filled_order_does_not_cancel_a_newer_order);
    return UNITY_END();
}
