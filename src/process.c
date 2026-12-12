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

void process_reset(Process *p)
{
    p->state              = STATE_NEW;
    p->cur_burst          = 0;
    p->remaining_in_burst = p->cpu_bursts[0];
    p->io_remaining       = 0;
    p->cpu_time_used      = 0;
    p->first_run_time     = -1;
    p->finish_time        = -1;
}

static void make_process(Process *p, int pid, ProcType type, int arrival, int cpu_burst)
{
    memset(p, 0, sizeof *p);
    p->pid = pid;
    snprintf(p->name, NAME_LEN, "P%d", pid);
    p->type          = type;
    p->arrival_time  = arrival;
    p->cpu_bursts[0] = cpu_burst;
    p->n_cpu_bursts  = 1;
    process_reset(p);
}

int load_sample_workload(Process procs[])
{
    int n = 0;
    make_process(&procs[n++], 1, CPU_BOUND, 0,  350);
    make_process(&procs[n++], 2, IO_BOUND,  0,  120);
    make_process(&procs[n++], 3, MIXED,     50, 250);
    return n;
}
