#include <stdio.h>
#include "process.h"
#include "scheduler.h"

#define INITIAL_QUANTUM 100  /* ms, sesuai soal          */
#define CONTEXT_SWITCH  0    /* ms, Tahap 1 diabaikan     */

static void print_workload(const Process procs[], int n)
{
    printf("Initial sample processes:\n");
    printf("  %-4s %-10s %-8s %s\n", "PID", "Type", "Arrival", "Burst time");
    for (int i = 0; i < n; i++)
        printf("  %-4s %-10s %-8d %d ms\n", procs[i].name, proc_type_str(procs[i].type),
               procs[i].arrival_time, process_total_cpu(&procs[i]));
    printf("\n");
}

/* TODO Tahap 5: pindahkan ke metrics.c dan tambahkan perbandingan Static vs Dynamic. */
static void print_results(const Process procs[], int n, const SimResult *r)
{
    double sum_wt = 0, sum_tat = 0, sum_rt = 0;

    printf("\n  %-4s %-10s %-8s %-6s %-7s %-10s %-8s %s\n",
           "PID", "Type", "Arrival", "Burst", "Finish", "Turnaround", "Waiting", "Response");
    for (int i = 0; i < n; i++) {
        const Process *p = &procs[i];
        int burst = process_total_cpu(p);
        int tat   = p->finish_time - p->arrival_time;
        /* Tahap 1 belum ada I/O, jadi waiting = turnaround - burst CPU.
         * TODO Tahap 2: kurangi juga total waktu I/O. */
        int wt    = tat - burst;
        int rt    = p->first_run_time - p->arrival_time;
        sum_wt += wt; sum_tat += tat; sum_rt += rt;
        printf("  %-4s %-10s %-8d %-6d %-7d %-10d %-8d %d\n",
               p->name, proc_type_str(p->type), p->arrival_time, burst,
               p->finish_time, tat, wt, rt);
    }

    printf("\n  Average waiting time    : %.2f ms\n", sum_wt / n);
    printf("  Average turnaround time : %.2f ms\n", sum_tat / n);
    printf("  Average response time   : %.2f ms\n", sum_rt / n);
    printf("  Context switches        : %d\n", r->context_switches);
    printf("  CPU utilization         : %.2f %%\n", 100.0 * r->busy_time / r->total_time);
    printf("  Throughput              : %.4f process/ms\n", (double)n / r->total_time);
}

int main(void)
{
    Process procs[MAX_PROCESSES];
    int n = load_sample_workload(procs);

    printf("=== Time-Sharing Simulator (Tahap 1: Static Round Robin) ===\n\n");
    print_workload(procs, n);

    SimConfig cfg = {
        .dynamic         = 0,
        .initial_quantum = INITIAL_QUANTUM,
        .context_switch  = CONTEXT_SWITCH,
        .verbose         = 1,
    };
    SimResult res;

    run_simulation(procs, n, &cfg, &res);
    print_results(procs, n, &res);

    return 0;
}
