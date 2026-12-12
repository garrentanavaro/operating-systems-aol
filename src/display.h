#ifndef DISPLAY_H
#define DISPLAY_H

#include "process.h"
#include "queue.h"
#include "quantum.h"
#include "scheduler.h"

typedef struct {
    int              dynamic;
    int              now;
    const Process   *procs;
    int              n;
    const Queue     *ready;
    int              running;       // index of the running process, -1 = none
    int              quantum;
    int              prev_quantum;
    double           usage;         // usage of the last slice, < 0 = none yet
    Adjustment       adj;
    const SimResult *res;
} Frame;

void display_begin(void);
void display_end(void);
void display_add_event(const char *text);
void display_add_slice(const char *name, int len);
void display_draw(const Frame *f);
void display_pause(int ms);

#endif
