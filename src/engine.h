//
// Created by Albert Onea on 13/11/2026.
//
#pragma once

#ifndef ORDER_MATCHING_ENGINE_ENGINE_H
#define ORDER_MATCHING_ENGINE_ENGINE_H
#include <stdbool.h>

typedef struct Orderbook Orderbook;
typedef struct Matches Matches;

Orderbook* orderbook_create();
void orderbook_destroy(Orderbook* orderbook);

Matches* place_order(Orderbook* orderbook, bool isBuy, uint64_t price, uint64_t quantity);


#endif //ORDER_MATCHING_ENGINE_ENGINE_H