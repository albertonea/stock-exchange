#include "queue.h"

#include <stdlib.h>

struct Queue {
    Order* head;
    Order* tail;
};

Queue* queue_create(void) {
    return calloc(1, sizeof(Queue));
}

void queue_destroy(Queue* queue) {
    free(queue);
}

bool queue_is_empty(const Queue* queue) {
    return queue->head == NULL;
}

Order* queue_front(const Queue* queue) {
    return queue->head;
}

void queue_push(Queue* queue, Order* order) {
    order->prev = queue->tail;
    order->next = NULL;
    if (queue->tail == NULL) queue->head = order;
    else queue->tail->next = order;
    queue->tail = order;
}

void queue_unlink(Queue* queue, Order* order) {
    if (order->prev == NULL) queue->head = order->next;
    else order->prev->next = order->next;

    if (order->next == NULL) queue->tail = order->prev;
    else order->next->prev = order->prev;
}
