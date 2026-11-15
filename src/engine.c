#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "engine.h"

#define MAX_PRICE 10000

typedef struct {
    uint64_t qty[MAX_PRICE + 1];
    uint64_t best;
    uint64_t empty;
    int step;
} Side;

struct Orderbook {
    Side asks;
    Side bids;
};

Side bids_create(void) {
    Side bids;
    bids.best = 0;
    bids.empty = 0;
    bids.step = -1;
    return bids;
}

Side asks_create(void) {
    Side asks;
    asks.best = UINT64_MAX;
    asks.empty = UINT64_MAX;
    asks.step = 1;
    return asks;
}

Orderbook* orderbook_create(void) {
    Orderbook* orderbook = calloc(1, sizeof(Orderbook));
    Side bids = bids_create();
    Side asks = asks_create();
    orderbook->bids = bids;
    orderbook->asks = asks;
    return orderbook;
}

void orderbook_destroy(Orderbook* orderbook) {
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



static void advance_best(Side* s) {
    for (uint64_t p = s->best; p <= MAX_PRICE; p += s->step)
        if (s->qty[p] > 0) { s->best = p; return; }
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

static uint64_t take_from_best(Side* s, uint64_t wanted, Matches* m) {
    uint64_t fill = wanted < s->qty[s->best] ? wanted : s->qty[s->best];
    matches_push(m, (Match){ s->best, fill });
    s->qty[s->best] -= fill;
    if (s->qty[s->best] == 0) advance_best(s);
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

static void rest_order(Side* s, uint64_t price, uint64_t qty) {
    s->qty[price] += qty;
    if (side_is_empty(s) || is_better_price(s, price, s->best)) s->best = price;
}

OrderStatus place_order(Orderbook* book, bool isBid, uint64_t price, uint64_t qty, Matches* m) {
    if (qty == 0)          return FAILED_ZERO_QUANTITY;
    if (price > MAX_PRICE) return FAILED_PRICE_TOO_FAR;

    Side* own      = isBid ? &book->bids : &book->asks;
    Side* opposite = isBid ? &book->asks : &book->bids;

    uint64_t remaining_qty = match_against(opposite, price, qty, m);
    if (remaining_qty > 0) rest_order(own, price, remaining_qty);
    return ORDER_OK;
}

uint64_t best_bid(Orderbook* orderbook) {
    return orderbook->bids.best;
}

uint64_t best_ask(Orderbook* orderbook) {
    return orderbook->asks.best;
}
