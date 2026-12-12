#include "queue.h"

void queue_init(Queue *q)
{
    q->head  = 0;
    q->count = 0;
}

int queue_is_empty(const Queue *q)
{
    return q->count == 0;
}

int queue_push(Queue *q, int idx)
{
    if (q->count == MAX_PROCESSES)
        return -1;
    q->items[(q->head + q->count) % MAX_PROCESSES] = idx;
    q->count++;
    return 0;
}

int queue_pop(Queue *q)
{
    if (q->count == 0)
        return -1;
    int idx = q->items[q->head];
    q->head = (q->head + 1) % MAX_PROCESSES;
    q->count--;
    return idx;
}

int queue_peek_at(const Queue *q, int i)
{
    if (i < 0 || i >= q->count)
        return -1;
    return q->items[(q->head + i) % MAX_PROCESSES];
}
