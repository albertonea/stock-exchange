#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "engine.h"
#include "order_pool.h"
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
    OrderPool* pool;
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
    orderbook->pool = order_pool_create();
    if (orderbook->pool == NULL) { free(orderbook); return NULL; }
    side_init(&orderbook->bids, 0, -1);
    side_init(&orderbook->asks, UINT64_MAX, 1);
    return orderbook;
}

void orderbook_destroy(Orderbook* orderbook) {
    side_destroy(&orderbook->bids);
    side_destroy(&orderbook->asks);
    order_pool_destroy(orderbook->pool);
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

static void remove_order(OrderPool* pool, Side* s, Order* order) {
    uint64_t price = order->price;
    Queue* level = s->levels[price];
    queue_unlink(level, order);
    order_pool_release(pool, order);
    if (price == s->best && queue_is_empty(level)) advance_best(s);
}

static uint64_t take_from_best(OrderPool* pool, Side* s, uint64_t wanted, Matches* m) {
    Order* resting = queue_front(s->levels[s->best]);
    uint64_t fill = wanted < resting->quantity ? wanted : resting->quantity;
    matches_push(m, (Match){ s->best, fill });
    if (fill == resting->quantity) remove_order(pool, s, resting);
    else resting->quantity -= fill;
    return fill;
}

static bool crosses(const Side* resting, uint64_t limit) {
    if (side_is_empty(resting)) return false;
    return resting->step > 0 ? resting->best <= limit : resting->best >= limit;
}

static uint64_t match_against(OrderPool* pool, Side* resting, uint64_t limit, uint64_t qty, Matches* m) {
    while (qty > 0 && crosses(resting, limit))
        qty -= take_from_best(pool, resting, qty, m);
    return qty;
}

static Order* rest_order(OrderPool* pool, Side* s, bool isBid, uint64_t price, uint64_t qty) {
    if (s->levels[price] == NULL) {
        s->levels[price] = queue_create();
        if (s->levels[price] == NULL) return NULL;
    }
    Order* order = order_pool_acquire(pool);
    if (order == NULL) return NULL;
    order->is_bid = isBid;
    order->price = price;
    order->quantity = qty;
    queue_push(s->levels[price], order);
    if (side_is_empty(s) || is_better_price(s, price, s->best)) s->best = price;
    return order;
}

OrderStatus place_order(Orderbook* book, bool isBid, uint64_t price, uint64_t qty, Matches* m, uint64_t* order_id) {
    if (order_id != NULL) *order_id = ORDER_ID_NONE;
    if (qty == 0)          return FAILED_ZERO_QUANTITY;
    if (price > MAX_PRICE) return FAILED_PRICE_TOO_FAR;

    Side* own      = isBid ? &book->bids : &book->asks;
    Side* opposite = isBid ? &book->asks : &book->bids;

    uint64_t remaining_qty = match_against(book->pool, opposite, price, qty, m);
    if (remaining_qty == 0) return ORDER_OK;

    Order* order = rest_order(book->pool, own, isBid, price, remaining_qty);
    if (order == NULL) return FAILED_OUT_OF_MEMORY;
    if (order_id != NULL) *order_id = order->id;
    return ORDER_OK;
}

OrderStatus place_market_order(Orderbook* book, bool isBid, uint64_t qty, Matches* m) {
    if (qty == 0) return FAILED_ZERO_QUANTITY;

    Side* opposite = isBid ? &book->asks : &book->bids;
    if (side_is_empty(opposite)) return FAILED_NO_LIQUIDITY;

    uint64_t any_price = isBid ? MAX_PRICE : 0;
    match_against(book->pool, opposite, any_price, qty, m);
    return ORDER_OK;
}

OrderStatus cancel_order(Orderbook* book, uint64_t order_id) {
    Order* order = order_pool_get(book->pool, order_id);
    if (order == NULL) return FAILED_ORDER_NOT_FOUND;
    remove_order(book->pool, order->is_bid ? &book->bids : &book->asks, order);
    return ORDER_OK;
}

uint64_t best_bid(Orderbook* orderbook) {
    return orderbook->bids.best;
}

uint64_t best_ask(Orderbook* orderbook) {
    return orderbook->asks.best;
}
