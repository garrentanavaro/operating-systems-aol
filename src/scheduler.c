#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <limits.h>
#include "scheduler.h"
#include "queue.h"
#include "quantum.h"
#include "display.h"

static void emit(const SimConfig *cfg, const char *fmt, ...)
{
    char line[128];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);

    if (cfg->display)
        display_add_event(line);
    else if (cfg->verbose)
        puts(line);
}

static void refresh(const SimConfig *cfg, const Frame *fr)
{
    if (!cfg->display)
        return;
    display_draw(fr);
    display_pause(cfg->delay_ms);
}

static void make_ready(Process *p, int idx, int t, Queue *ready)
{
    p->state       = STATE_READY;
    p->ready_since = t;
    queue_push(ready, idx);
}

// Move every process that arrived or finished I/O by `now` into the ready
// queue, in the order the events happened.
static void admit_ready(Process procs[], int n, int *next, int now, Queue *ready,
                        const SimConfig *cfg)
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

        if (is_arrival) {
            (*next)++;
            emit(cfg, "[t=%5d]          %-3s arrived -> READY", pick_time, procs[pick].name);
        } else {
            emit(cfg, "[t=%5d]          %-3s I/O done -> READY", pick_time, procs[pick].name);
        }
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

    Frame fr = {
        .dynamic = cfg->dynamic, .procs = procs, .n = n, .ready = &ready,
        .running = -1, .quantum = quantum, .prev_quantum = 0,
        .usage = -1, .adj = ADJ_NONE, .res = res,
    };

    if (cfg->display)
        display_begin();

    while (finished < n) {
        admit_ready(procs, n, &next_arrival, now, &ready, cfg);

        // nothing ready: CPU sits idle until the next arrival or I/O completion
        if (queue_is_empty(&ready)) {
            int t = next_event_time(procs, n, next_arrival);
            res->idle_time += t - now;
            emit(cfg, "[t=%5d -> %5d] CPU idle", now, t);
            if (cfg->display)
                display_add_slice("idle", t - now);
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

        fr.now     = now;
        fr.running = idx;
        fr.quantum = quantum;
        refresh(cfg, &fr);

        int run = p->remaining_in_burst < quantum ? p->remaining_in_burst : quantum;
        int start = now;
        now                   += run;
        p->remaining_in_burst -= run;
        p->cpu_time_used      += run;
        res->busy_time        += run;
        last_running           = idx;

        char outcome[48];
        int preempted = 0;
        if (p->remaining_in_burst > 0) {
            preempted = 1;
            p->state  = STATE_READY;
            snprintf(outcome, sizeof outcome, "preempted, %d ms left", p->remaining_in_burst);
        } else if (p->cur_burst + 1 < p->n_cpu_bursts) {
            // each process has its own I/O device, so I/O runs in parallel
            p->state      = STATE_WAITING;
            p->io_done_at = now + p->io_bursts[p->cur_burst];
            p->cur_burst++;
            p->remaining_in_burst = p->cpu_bursts[p->cur_burst];
            snprintf(outcome, sizeof outcome, "-> I/O until t=%d", p->io_done_at);
        } else {
            p->state       = STATE_TERMINATED;
            p->finish_time = now;
            finished++;
            snprintf(outcome, sizeof outcome, "-> TERMINATED");
        }
        emit(cfg, "[t=%5d -> %5d] %-3s ran %3d ms (q=%d)  %s",
             start, now, p->name, run, quantum, outcome);
        if (cfg->display)
            display_add_slice(p->name, run);

        double usage   = cpu_usage(run, quantum);
        Adjustment adj = ADJ_NONE;
        int prev       = quantum;

        if (cfg->dynamic) {
            adj     = quantum_adjustment(usage);
            quantum = next_quantum(quantum, adj);
            if (quantum > prev) res->quantum_increases++;
            if (quantum < prev) res->quantum_decreases++;
            if (quantum < res->min_quantum) res->min_quantum = quantum;
            if (quantum > res->max_quantum) res->max_quantum = quantum;

            emit(cfg, "%19s usage %5.1f%%, %s, quantum %d -> %d",
                 "", usage, adjustment_str(adj), prev, quantum);
        }

        // processes that became ready during this run go in before the preempted one
        admit_ready(procs, n, &next_arrival, now, &ready, cfg);
        if (preempted)
            make_ready(p, idx, now, &ready);

        fr.now          = now;
        fr.running      = -1;
        fr.prev_quantum = prev;
        fr.quantum      = quantum;
        fr.usage        = usage;
        fr.adj          = adj;
        refresh(cfg, &fr);
    }

    res->total_time = now;

    if (cfg->display)
        display_end();
}
