#ifndef QUEUE_H
#define QUEUE_H

#include "process.h"

// circular FIFO of process indices
typedef struct {
    int items[MAX_PROCESSES];
    int head;
    int count;
} Queue;

void queue_init(Queue *q);
int  queue_is_empty(const Queue *q);
int  queue_push(Queue *q, int idx);
int  queue_pop(Queue *q);
int  queue_peek_at(const Queue *q, int i);

#endif
