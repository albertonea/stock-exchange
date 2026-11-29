//
// Created by Albert Onea on 16/11/2026.
//

#include "queue.h"

#include <stdint.h>
#include <stdlib.h>

struct Node {
    uint64_t quantity;
    struct Node* next;
};

struct Queue {
    struct Node* head;
    struct Node* tail;
};

static struct Node* node_create(uint64_t quantity) {
    struct Node* node = malloc(sizeof *node);
    if (node == NULL) return NULL;
    node->quantity = quantity;
    node->next = NULL;
    return node;
}

static void node_destroy(struct Node* node) {
    free(node);
}

Queue* queue_create(void) {
    Queue* queue = calloc(1, sizeof(Queue));
    if (queue == NULL) return NULL;
    queue->head = NULL;
    queue->tail = NULL;
    return queue;
}

void queue_destroy(Queue* queue) {
    struct Node* current = queue->head;
    while (current != NULL) {
        struct Node* next = current->next;
        node_destroy(current);
        current = next;
    }

    free(queue);
}

bool queue_is_empty(const Queue* queue) {
    return queue->head == NULL;
}

bool queue_push(Queue* queue, uint64_t quantity) {
    struct Node* node = node_create(quantity);
    if (node == NULL) return false;

    if (queue->tail == NULL) {
        queue->head = node;
    } else {
        queue->tail->next = node;
    }
    queue->tail = node;
    return true;
}

uint64_t queue_peek(const Queue* queue) {
    if (queue_is_empty(queue)) return 0;
    return queue->head->quantity;
}

uint64_t queue_pop(Queue* queue) {
    if (queue_is_empty(queue)) return 0;
    struct Node* front = queue->head;
    uint64_t quantity = front->quantity;
    queue->head = front->next;
    if (queue->head == NULL) queue->tail = NULL;
    node_destroy(front);
    return quantity;
}

void queue_reduce_front(Queue* queue, uint64_t amount) {
    queue->head->quantity -= amount;
}


