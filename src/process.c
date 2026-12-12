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

/* Helper untuk membuat proses dengan satu burst CPU. */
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
    /* Workload kecil Tahap 1, cukup sederhana untuk dicek dengan tangan.
     * TODO Tahap 2: beri setiap jenis proses pola burst CPU/I/O-nya sendiri:
     *   CPU-bound : burst CPU panjang, I/O jarang     (mis. 400, io 20, 350)
     *   I/O-bound : burst CPU pendek, I/O sering      (mis. 20, io 80, 15, io 80, ...)
     *   Mixed     : di antara keduanya                (mis. 120, io 50, 90, io 50, ...) */
    int n = 0;
    make_process(&procs[n++], 1, CPU_BOUND, 0,  350);
    make_process(&procs[n++], 2, IO_BOUND,  0,  120);
    make_process(&procs[n++], 3, MIXED,     50, 250);
    return n;
}
