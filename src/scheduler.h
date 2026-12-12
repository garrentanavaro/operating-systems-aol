#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "process.h"

typedef struct {
    int dynamic;          // 0 = static RR, 1 = dynamic quantum
    int initial_quantum;  // ms
    int context_switch;   // ms
    int verbose;          // print a text log
    int display;          // real-time screen instead of the text log
    int delay_ms;         // pause between screen updates
} SimConfig;

typedef struct {
    int total_time;
    int busy_time;
    int idle_time;
    int switch_time;
    int context_switches;
    int dispatches;

    int quantum_increases;
    int quantum_decreases;
    int min_quantum;
    int max_quantum;
    long sum_quantum;     // for the average quantum per dispatch
} SimResult;

void run_simulation(Process procs[], int n, const SimConfig *cfg, SimResult *res);

#endif
