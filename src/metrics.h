#ifndef METRICS_H
#define METRICS_H

#include <stdio.h>
#include "process.h"
#include "scheduler.h"

typedef struct {
    double avg_waiting;
    double avg_turnaround;
    double avg_response;
    double avg_waiting_type[3];   // indexed by ProcType
    int    context_switches;
    double cpu_util;              // %
    double throughput;            // processes per second
    int    total_time;
    double avg_quantum;
} Metrics;

void compute_metrics(const Process procs[], int n, const SimResult *r, Metrics *m);

void print_workload(const Process procs[], int n);
void print_results(const Process procs[], int n, const SimConfig *cfg,
                   const SimResult *r, const Metrics *m);
void print_comparison(const char *scenario, int cs, const Metrics *st, const Metrics *dy);

void csv_header(FILE *f);
void csv_row(FILE *f, const char *scenario, const char *algo, int cs, const Metrics *m);

#endif
