//
// Created by Albert Onea on 16/11/2026.
//

#ifndef ORDER_MATCHING_ENGINE_QUEUE_H
#define ORDER_MATCHING_ENGINE_QUEUE_H

#include <stdbool.h>
#include <stdint.h>

typedef struct Queue Queue;

Queue* queue_create(void);
void queue_destroy(Queue* queue);

bool queue_is_empty(const Queue* queue);
bool queue_push(Queue* queue, uint64_t quantity);
uint64_t queue_peek(const Queue* queue);
uint64_t queue_pop(Queue* queue);
void queue_reduce_front(Queue* queue, uint64_t amount);

#endif //ORDER_MATCHING_ENGINE_QUEUE_H