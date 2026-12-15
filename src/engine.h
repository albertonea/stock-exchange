#pragma once

#ifndef ORDER_MATCHING_ENGINE_ENGINE_H
#define ORDER_MATCHING_ENGINE_ENGINE_H
#include <stdbool.h>
#include <stdint.h>

typedef enum {
   ORDER_OK,
   FAILED_ZERO_QUANTITY,
   FAILED_OUT_OF_MEMORY,
   FAILED_PRICE_TOO_FAR,
   FAILED_NO_LIQUIDITY,
   FAILED_ORDER_NOT_FOUND,
} OrderStatus;

#define ORDER_ID_NONE 0

typedef struct Orderbook Orderbook;

typedef struct {
   uint64_t price;
   uint64_t quantity;
} Match;

typedef struct {
   Match* matched;
   int count;
   int capacity;
} Matches;


Orderbook* orderbook_create(void);
void orderbook_destroy(Orderbook* orderbook);

Matches* matches_create(void);
void matches_destroy(Matches* matches);


OrderStatus place_order(Orderbook* orderbook, bool isBid, uint64_t price, uint64_t quantity, Matches* out, uint64_t* order_id);
OrderStatus place_market_order(Orderbook* orderbook, bool isBid, uint64_t quantity, Matches* out);
OrderStatus cancel_order(Orderbook* orderbook, uint64_t order_id);
uint64_t best_bid(Orderbook* orderbook);
uint64_t best_ask(Orderbook* orderbook);


#endif