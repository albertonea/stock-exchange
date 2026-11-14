//
// Created by Albert Onea on 13/11/2026.
//
#pragma once

#ifndef ORDER_MATCHING_ENGINE_ENGINE_H
#define ORDER_MATCHING_ENGINE_ENGINE_H
#include <stdbool.h>
#include <stdint.h>

typedef enum {
   ORDER_OK,
   FAILED_ZERO_QUANTITY
} OrderStatus;

typedef struct Orderbook Orderbook;
typedef struct Matches Matches;

Orderbook* orderbook_create(void);
void orderbook_destroy(Orderbook* orderbook);

Matches* create_matches(void);

OrderStatus place_order(Orderbook* orderbook, bool isBuy, uint64_t price, uint64_t quantity, Matches* out);
uint64_t best_buy(Orderbook* orderbook);
uint64_t best_sell(Orderbook* orderbook);


#endif //ORDER_MATCHING_ENGINE_ENGINE_H