#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "engine.h"

struct Orderbook {
    void* buy;
    void* sell;
};

struct Matches {
    void* matched;
};

Orderbook* orderbook_create(void) {
    Orderbook* orderbook = malloc(sizeof(Orderbook));
    return orderbook;
}

void orderbook_destroy(Orderbook* orderbook) {
    free(orderbook);
}

Matches* place_order(Orderbook* orderbook, bool isBuy, u_int64_t price, u_int64_t quantity) {
    if (quantity == 0) {
        return NULL;
    }
    return malloc(sizeof(Matches));
}
