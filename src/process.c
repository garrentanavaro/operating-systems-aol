#include <stdio.h>
#include <string.h>
#include "process.h"

const char *proc_type_str(ProcType t)
{
    switch (t) {
    case CPU_BOUND: return "CPU-bound";
    case IO_BOUND:  return "I/O-bound";
    case MIXED:     return "Mixed";
    }
    return "?";
}

const char *proc_state_str(ProcState s)
{
    switch (s) {
    case STATE_NEW:        return "NEW";
    case STATE_READY:      return "READY";
    case STATE_RUNNING:    return "RUNNING";
    case STATE_WAITING:    return "WAITING";
    case STATE_TERMINATED: return "TERMINATED";
    }
    return "?";
}

int process_total_cpu(const Process *p)
{
    int total = 0;
    for (int i = 0; i < p->n_cpu_bursts; i++)
        total += p->cpu_bursts[i];
    return total;
}

int process_total_io(const Process *p)
{
    int total = 0;
    for (int i = 0; i < p->n_cpu_bursts - 1; i++)
        total += p->io_bursts[i];
    return total;
}

void process_reset(Process *p)
{
    p->state              = STATE_NEW;
    p->cur_burst          = 0;
    p->remaining_in_burst = p->cpu_bursts[0];
    p->io_done_at         = 0;
    p->ready_since        = 0;
    p->cpu_time_used      = 0;
    p->waiting_time       = 0;
    p->first_run_time     = -1;
    p->finish_time        = -1;
}

typedef struct {
    ProcType type;
    int      arrival;
    int      n_cpu;
    int      cpu[MAX_BURSTS];
    int      io[MAX_BURSTS];   // n_cpu - 1 entries
} ProcDef;

// CPU-bound: long CPU bursts, little I/O
// I/O-bound: short CPU bursts, frequent I/O
static const ProcDef mixed_set[] = {
    { CPU_BOUND, 0,   3, {400, 350, 300},       {20, 20} },
    { IO_BOUND,  0,   5, {20, 15, 25, 20, 15},  {80, 90, 70, 80} },
    { MIXED,     30,  3, {120, 90, 110},        {50, 60} },
    { CPU_BOUND, 60,  2, {300, 450},            {30} },
    { IO_BOUND,  100, 4, {10, 20, 15, 10},      {100, 60, 90} },
    { MIXED,     150, 3, {80, 140, 60},         {40, 70} },
};

static const ProcDef cpu_heavy_set[] = {
    { CPU_BOUND, 0,   2, {500, 400},            {30} },
    { CPU_BOUND, 20,  3, {350, 450, 300},       {20, 20} },
    { CPU_BOUND, 40,  1, {600},                 {0} },
    { CPU_BOUND, 80,  2, {300, 300},            {40} },
    { MIXED,     100, 3, {100, 80, 120},        {50, 50} },
    { IO_BOUND,  120, 3, {15, 20, 10},          {80, 90} },
};

static const ProcDef io_heavy_set[] = {
    { IO_BOUND,  0,   5, {10, 15, 10, 20, 10},  {60, 70, 60, 80} },
    { IO_BOUND,  10,  4, {20, 10, 15, 10},      {90, 80, 100} },
    { IO_BOUND,  20,  5, {15, 15, 15, 15, 15},  {50, 50, 50, 50} },
    { IO_BOUND,  40,  4, {5, 10, 10, 5},        {120, 100, 110} },
    { MIXED,     60,  3, {90, 70, 100},         {60, 40} },
    { CPU_BOUND, 80,  2, {400, 300},            {30} },
};

#define LEN(a) ((int)(sizeof(a) / sizeof((a)[0])))

static const struct {
    const char    *name;
    const ProcDef *defs;
    int            count;
} scenarios[N_SCENARIOS] = {
    { "Mixed",     mixed_set,     LEN(mixed_set) },
    { "CPU-heavy", cpu_heavy_set, LEN(cpu_heavy_set) },
    { "I/O-heavy", io_heavy_set,  LEN(io_heavy_set) },
};

const char *scenario_name(int s)
{
    return scenarios[s].name;
}

int load_workload(int s, Process procs[])
{
    int n = scenarios[s].count;

    for (int i = 0; i < n; i++) {
        const ProcDef *d = &scenarios[s].defs[i];
        Process *p = &procs[i];

        memset(p, 0, sizeof *p);
        p->pid = i + 1;
        snprintf(p->name, NAME_LEN, "P%d", p->pid);
        p->type         = d->type;
        p->arrival_time = d->arrival;
        p->n_cpu_bursts = d->n_cpu;
        for (int b = 0; b < d->n_cpu; b++)
            p->cpu_bursts[b] = d->cpu[b];
        for (int b = 0; b < d->n_cpu - 1; b++)
            p->io_bursts[b] = d->io[b];
        process_reset(p);
    }
    return n;
}
