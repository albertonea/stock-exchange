#include "order_pool.h"

#include <stdlib.h>

#define CHUNK_BITS 12
#define CHUNK_SIZE ((uint64_t)1 << CHUNK_BITS)
#define CHUNK_MASK (CHUNK_SIZE - 1)
#define SLOT_MASK 0xFFFFFFFFULL

struct OrderPool {
    Order** chunks;
    uint64_t chunk_count;
    uint64_t chunk_capacity;
    uint64_t slots_used;
    Order* free_list;
};

static uint64_t make_id(uint64_t generation, uint64_t slot) {
    return (generation << 32) | (slot + 1);
}

static uint64_t slot_of(uint64_t id) {
    return (id & SLOT_MASK) - 1;
}

static uint64_t generation_of(uint64_t id) {
    return id >> 32;
}

static Order* at(const OrderPool* pool, uint64_t slot) {
    return &pool->chunks[slot >> CHUNK_BITS][slot & CHUNK_MASK];
}

OrderPool* order_pool_create(void) {
    return calloc(1, sizeof(OrderPool));
}

void order_pool_destroy(OrderPool* pool) {
    if (pool == NULL) return;
    for (uint64_t i = 0; i < pool->chunk_count; i++) free(pool->chunks[i]);
    free(pool->chunks);
    free(pool);
}

static bool add_chunk(OrderPool* pool) {
    if (pool->chunk_count == pool->chunk_capacity) {
        uint64_t capacity = pool->chunk_capacity ? pool->chunk_capacity * 2 : 16;
        Order** chunks = realloc(pool->chunks, capacity * sizeof *chunks);
        if (chunks == NULL) return false;
        pool->chunks = chunks;
        pool->chunk_capacity = capacity;
    }
    Order* chunk = malloc(CHUNK_SIZE * sizeof *chunk);
    if (chunk == NULL) return false;
    pool->chunks[pool->chunk_count++] = chunk;
    return true;
}

static Order* fresh_slot(OrderPool* pool) {
    if (pool->slots_used == pool->chunk_count * CHUNK_SIZE && !add_chunk(pool)) return NULL;
    uint64_t slot = pool->slots_used++;
    Order* order = at(pool, slot);
    order->id = make_id(0, slot);
    return order;
}

Order* order_pool_acquire(OrderPool* pool) {
    Order* order = pool->free_list;
    if (order != NULL) pool->free_list = order->next;
    else if ((order = fresh_slot(pool)) == NULL) return NULL;

    order->in_use = true;
    order->prev = NULL;
    order->next = NULL;
    return order;
}

Order* order_pool_get(const OrderPool* pool, uint64_t id) {
    uint64_t slot = slot_of(id);
    if (slot >= pool->slots_used) return NULL;
    Order* order = at(pool, slot);
    return order->in_use && order->id == id ? order : NULL;
}

void order_pool_release(OrderPool* pool, Order* order) {
    order->in_use = false;
    order->id = make_id(generation_of(order->id) + 1, slot_of(order->id));
    order->next = pool->free_list;
    pool->free_list = order;
}
