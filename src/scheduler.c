#include <stdio.h>
#include <string.h>
#include <limits.h>
#include "scheduler.h"
#include "queue.h"
#include "quantum.h"

static void make_ready(Process *p, int idx, int t, Queue *ready)
{
    p->state       = STATE_READY;
    p->ready_since = t;
    queue_push(ready, idx);
}

// Move every process that arrived or finished I/O by `now` into the ready
// queue, in the order the events happened.
static void admit_ready(Process procs[], int n, int *next, int now, Queue *ready, int verbose)
{
    for (;;) {
        int pick = -1, pick_time = INT_MAX, is_arrival = 0;

        if (*next < n && procs[*next].arrival_time <= now) {
            pick       = *next;
            pick_time  = procs[*next].arrival_time;
            is_arrival = 1;
        }
        for (int i = 0; i < n; i++) {
            if (procs[i].state == STATE_WAITING && procs[i].io_done_at <= now &&
                procs[i].io_done_at < pick_time) {
                pick       = i;
                pick_time  = procs[i].io_done_at;
                is_arrival = 0;
            }
        }
        if (pick == -1)
            break;

        if (is_arrival)
            (*next)++;
        else if (verbose)
            printf("[t=%5d]          %-3s I/O done -> READY\n", pick_time, procs[pick].name);

        make_ready(&procs[pick], pick, pick_time, ready);
    }
}

static int next_event_time(const Process procs[], int n, int next)
{
    int t = INT_MAX;
    if (next < n)
        t = procs[next].arrival_time;
    for (int i = 0; i < n; i++)
        if (procs[i].state == STATE_WAITING && procs[i].io_done_at < t)
            t = procs[i].io_done_at;
    return t;
}

void run_simulation(Process procs[], int n, const SimConfig *cfg, SimResult *res)
{
    Queue ready;
    queue_init(&ready);
    memset(res, 0, sizeof *res);

    for (int i = 0; i < n; i++)
        process_reset(&procs[i]);

    int now          = 0;
    int next_arrival = 0;
    int finished     = 0;
    int last_running = -1;
    int quantum      = cfg->initial_quantum;

    res->min_quantum = quantum;
    res->max_quantum = quantum;

    while (finished < n) {
        admit_ready(procs, n, &next_arrival, now, &ready, cfg->verbose);

        // nothing ready: CPU sits idle until the next arrival or I/O completion
        if (queue_is_empty(&ready)) {
            int t = next_event_time(procs, n, next_arrival);
            res->idle_time += t - now;
            if (cfg->verbose)
                printf("[t=%5d -> %5d] CPU idle\n", now, t);
            now = t;
            continue;
        }

        int idx = queue_pop(&ready);
        Process *p = &procs[idx];

        if (last_running != -1 && last_running != idx) {
            res->context_switches++;
            res->switch_time += cfg->context_switch;
            now += cfg->context_switch;
        }
        res->dispatches++;
        res->sum_quantum += quantum;

        p->waiting_time += now - p->ready_since;
        p->state = STATE_RUNNING;
        if (p->first_run_time < 0)
            p->first_run_time = now;

        int run = p->remaining_in_burst < quantum ? p->remaining_in_burst : quantum;
        int start = now;
        now                   += run;
        p->remaining_in_burst -= run;
        p->cpu_time_used      += run;
        res->busy_time        += run;
        last_running           = idx;

        if (cfg->verbose)
            printf("[t=%5d -> %5d] %-3s %-9s ran %4d ms (q=%d)", start, now,
                   p->name, proc_type_str(p->type), run, quantum);

        int preempted = 0;
        if (p->remaining_in_burst > 0) {
            preempted = 1;
            if (cfg->verbose)
                printf("  preempted, %d ms left\n", p->remaining_in_burst);
        } else if (p->cur_burst + 1 < p->n_cpu_bursts) {
            // each process has its own I/O device, so I/O runs in parallel
            p->state      = STATE_WAITING;
            p->io_done_at = now + p->io_bursts[p->cur_burst];
            p->cur_burst++;
            p->remaining_in_burst = p->cpu_bursts[p->cur_burst];
            if (cfg->verbose)
                printf("  -> I/O until t=%d\n", p->io_done_at);
        } else {
            p->state       = STATE_TERMINATED;
            p->finish_time = now;
            finished++;
            if (cfg->verbose)
                printf("  -> TERMINATED\n");
        }

        if (cfg->dynamic) {
            double usage   = cpu_usage(run, quantum);
            Adjustment adj = quantum_adjustment(usage);
            int prev       = quantum;

            quantum = next_quantum(quantum, adj);
            if (quantum > prev) res->quantum_increases++;
            if (quantum < prev) res->quantum_decreases++;
            if (quantum < res->min_quantum) res->min_quantum = quantum;
            if (quantum > res->max_quantum) res->max_quantum = quantum;

            if (cfg->verbose)
                printf("%19s usage %5.1f%%, %s, quantum %d -> %d\n",
                       "", usage, adjustment_str(adj), prev, quantum);
        }

        // processes that became ready during this run go in before the preempted one
        admit_ready(procs, n, &next_arrival, now, &ready, cfg->verbose);
        if (preempted)
            make_ready(p, idx, now, &ready);
    }

    res->total_time = now;
}
