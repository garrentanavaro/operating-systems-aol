#ifndef QUEUE_H
#define QUEUE_H

#include "process.h"

/* Antrean FIFO melingkar yang menyimpan indeks proses (bukan salinan struct). */
typedef struct {
    int items[MAX_PROCESSES];
    int head;
    int count;
} Queue;

void queue_init(Queue *q);
int  queue_is_empty(const Queue *q);
int  queue_push(Queue *q, int idx);  /* 0 jika berhasil, -1 jika penuh  */
int  queue_pop(Queue *q);            /* indeks proses, atau -1 jika kosong */
int  queue_peek_at(const Queue *q, int i); /* elemen ke-i dari depan (untuk tampilan) */

#endif
