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

// io must have n_cpu - 1 entries
static void make_process(Process *p, int pid, ProcType type, int arrival,
                         const int cpu[], const int io[], int n_cpu)
{
    memset(p, 0, sizeof *p);
    p->pid = pid;
    snprintf(p->name, NAME_LEN, "P%d", pid);
    p->type         = type;
    p->arrival_time = arrival;
    p->n_cpu_bursts = n_cpu;
    for (int i = 0; i < n_cpu; i++)
        p->cpu_bursts[i] = cpu[i];
    for (int i = 0; i < n_cpu - 1; i++)
        p->io_bursts[i] = io[i];
    process_reset(p);
}

#define LEN(a) ((int)(sizeof(a) / sizeof((a)[0])))

int load_sample_workload(Process procs[])
{
    // CPU-bound: long CPU bursts, little I/O
    static const int p1_cpu[] = {400, 350, 300},    p1_io[] = {20, 20};
    static const int p4_cpu[] = {300, 450},         p4_io[] = {30};
    // I/O-bound: short CPU bursts, frequent I/O
    static const int p2_cpu[] = {20, 15, 25, 20, 15}, p2_io[] = {80, 90, 70, 80};
    static const int p5_cpu[] = {10, 20, 15, 10},   p5_io[] = {100, 60, 90};
    // mixed
    static const int p3_cpu[] = {120, 90, 110},     p3_io[] = {50, 60};
    static const int p6_cpu[] = {80, 140, 60},      p6_io[] = {40, 70};

    int n = 0;
    make_process(&procs[n++], 1, CPU_BOUND, 0,   p1_cpu, p1_io, LEN(p1_cpu));
    make_process(&procs[n++], 2, IO_BOUND,  0,   p2_cpu, p2_io, LEN(p2_cpu));
    make_process(&procs[n++], 3, MIXED,     30,  p3_cpu, p3_io, LEN(p3_cpu));
    make_process(&procs[n++], 4, CPU_BOUND, 60,  p4_cpu, p4_io, LEN(p4_cpu));
    make_process(&procs[n++], 5, IO_BOUND,  100, p5_cpu, p5_io, LEN(p5_cpu));
    make_process(&procs[n++], 6, MIXED,     150, p6_cpu, p6_io, LEN(p6_cpu));
    return n;
}
