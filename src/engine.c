#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "engine.h"

// array indexed on tick size; idx = (price - min_price) / tick
// Min price - max price
// Price +- X% from reference price
struct Orderbook {
    void* buy;
    void* sell;
    uint64_t best_buy;
    uint64_t best_sell;
};

struct Matches {
    void* matched;
};

Orderbook* orderbook_create(void) {
    Orderbook* orderbook = calloc(1, sizeof(Orderbook));
    orderbook->best_buy = 0;
    orderbook->best_sell = UINT64_MAX;
    return orderbook;
}

Matches* create_matches(void) {
    Matches* matches = malloc(sizeof(Matches));
    return matches;
}

void orderbook_destroy(Orderbook* orderbook) {
    free(orderbook);
}

void update_best_buy_sell(Orderbook* orderbook, bool isBuy, uint64_t price) {
    if (isBuy && orderbook->best_buy < price) orderbook->best_buy = price;
    else if (orderbook->best_sell > price) orderbook->best_sell = price;
}

OrderStatus place_order(Orderbook* orderbook, bool isBuy, uint64_t price, uint64_t quantity, Matches* matches) {
    if (quantity == 0) {
        return FAILED_ZERO_QUANTITY;
    }

    update_best_buy_sell(orderbook, isBuy, price);

    return ORDER_OK;
}


uint64_t best_buy(Orderbook* orderbook) {
    return orderbook->best_buy;
}

uint64_t best_sell(Orderbook* orderbook) {
    return orderbook->best_sell;
}
