#ifndef ORDER_MATCHING_ENGINE_ORDER_POOL_H
#define ORDER_MATCHING_ENGINE_ORDER_POOL_H

#include <stdbool.h>
#include <stdint.h>

#define ORDER_ID_NONE 0

typedef struct Order {
    uint64_t id;
    uint64_t quantity;
    uint64_t price;
    struct Order* prev;
    struct Order* next;
    bool is_bid;
    bool in_use;
} Order;

typedef struct OrderPool OrderPool;

OrderPool* order_pool_create(void);
void order_pool_destroy(OrderPool* pool);

Order* order_pool_acquire(OrderPool* pool);
Order* order_pool_get(const OrderPool* pool, uint64_t id);
void order_pool_release(OrderPool* pool, Order* order);

#endif
