#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "engine.h"
#include "queue.h"

#define MAX_PRICE 10000

typedef struct {
    Queue* levels[MAX_PRICE + 1];
    uint64_t best;
    uint64_t empty;
    int step;
} Side;

struct Orderbook {
    Side asks;
    Side bids;
};

static void side_init(Side* s, uint64_t empty, int step) {
    s->best = empty;
    s->empty = empty;
    s->step = step;
}

static void side_destroy(Side* s) {
    for (uint64_t p = 0; p <= MAX_PRICE; p++)
        if (s->levels[p] != NULL) queue_destroy(s->levels[p]);
}

Orderbook* orderbook_create(void) {
    Orderbook* orderbook = calloc(1, sizeof(Orderbook));
    if (orderbook == NULL) return NULL;
    side_init(&orderbook->bids, 0, -1);
    side_init(&orderbook->asks, UINT64_MAX, 1);
    return orderbook;
}

void orderbook_destroy(Orderbook* orderbook) {
    side_destroy(&orderbook->bids);
    side_destroy(&orderbook->asks);
    free(orderbook);
}

Matches* matches_create(void) {
    Matches* m = malloc(sizeof *m);
    m->count = 0;
    m->capacity = 1;
    m->matched = malloc(m->capacity * sizeof *m->matched);
    return m;
}

void matches_destroy(Matches* m) {
    free(m->matched);
    free(m);
}


static bool is_better_price(const Side* s, uint64_t a, uint64_t b) {
    return s->step > 0 ? a < b : a > b;
}

static bool side_is_empty(const Side* s) { return s->best == s->empty; }

static bool level_has_orders(const Side* s, uint64_t price) {
    return s->levels[price] != NULL && !queue_is_empty(s->levels[price]);
}


static void advance_best(Side* s) {
    for (uint64_t p = s->best; p <= MAX_PRICE; p += s->step)
        if (level_has_orders(s, p)) { s->best = p; return; }
    s->best = s->empty;
}

bool matches_push(Matches* m, Match match) {
    if (m->count == m->capacity) {
        int new_capacity = m->capacity * 2;
        Match* tmp = realloc(m->matched, new_capacity * sizeof *m->matched);
        if (tmp == NULL) {
            return false;
        }
        m->matched = tmp;
        m->capacity = new_capacity;
    }
    m->matched[m->count++] = match;
    return true;
}

// Fills against the oldest order at the best price (price-time priority).
static uint64_t take_from_best(Side* s, uint64_t wanted, Matches* m) {
    Queue* level = s->levels[s->best];
    uint64_t resting = queue_peek(level);
    uint64_t fill = wanted < resting ? wanted : resting;
    matches_push(m, (Match){ s->best, fill });
    if (fill == resting) queue_pop(level);
    else queue_reduce_front(level, fill);
    if (queue_is_empty(level)) advance_best(s);
    return fill;
}

static bool crosses(const Side* resting, uint64_t limit) {
    if (side_is_empty(resting)) return false;
    return resting->step > 0 ? resting->best <= limit : resting->best >= limit;
}

static uint64_t match_against(Side* resting, uint64_t limit, uint64_t qty, Matches* m) {
    while (qty > 0 && crosses(resting, limit))
        qty -= take_from_best(resting, qty, m);
    return qty;
}

static bool rest_order(Side* s, uint64_t price, uint64_t qty) {
    if (s->levels[price] == NULL) {
        s->levels[price] = queue_create();
        if (s->levels[price] == NULL) return false;
    }
    if (!queue_push(s->levels[price], qty)) return false;
    if (side_is_empty(s) || is_better_price(s, price, s->best)) s->best = price;
    return true;
}

OrderStatus place_order(Orderbook* book, bool isBid, uint64_t price, uint64_t qty, Matches* m) {
    if (qty == 0)          return FAILED_ZERO_QUANTITY;
    if (price > MAX_PRICE) return FAILED_PRICE_TOO_FAR;

    Side* own      = isBid ? &book->bids : &book->asks;
    Side* opposite = isBid ? &book->asks : &book->bids;

    uint64_t remaining_qty = match_against(opposite, price, qty, m);
    if (remaining_qty > 0 && !rest_order(own, price, remaining_qty))
        return FAILED_OUT_OF_MEMORY;
    return ORDER_OK;
}

OrderStatus place_market_order(Orderbook* book, bool isBid, uint64_t qty, Matches* m) {
    if (qty == 0) return FAILED_ZERO_QUANTITY;

    Side* opposite = isBid ? &book->asks : &book->bids;
    if (side_is_empty(opposite)) return FAILED_NO_LIQUIDITY;

    uint64_t any_price = isBid ? MAX_PRICE : 0;
    match_against(opposite, any_price, qty, m);
    return ORDER_OK;
}

uint64_t best_bid(Orderbook* orderbook) {
    return orderbook->bids.best;
}

uint64_t best_ask(Orderbook* orderbook) {
    return orderbook->asks.best;
}
