#ifndef ORDER_MATCHING_ENGINE_QUEUE_H
#define ORDER_MATCHING_ENGINE_QUEUE_H

#include <stdbool.h>
#include "order_pool.h"

typedef struct Queue Queue;

Queue* queue_create(void);
void queue_destroy(Queue* queue);

bool queue_is_empty(const Queue* queue);
Order* queue_front(const Queue* queue);
void queue_push(Queue* queue, Order* order);
void queue_unlink(Queue* queue, Order* order);

#endif
