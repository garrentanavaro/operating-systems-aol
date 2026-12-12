#include "metrics.h"

void compute_metrics(const Process procs[], int n, const SimResult *r, Metrics *m)
{
    double sum_wt = 0, sum_tat = 0, sum_rt = 0;
    double type_wt[3] = {0};
    int    type_n[3]  = {0};

    for (int i = 0; i < n; i++) {
        const Process *p = &procs[i];
        sum_wt  += p->waiting_time;
        sum_tat += p->finish_time - p->arrival_time;
        sum_rt  += p->first_run_time - p->arrival_time;
        type_wt[p->type] += p->waiting_time;
        type_n[p->type]++;
    }

    m->avg_waiting    = sum_wt / n;
    m->avg_turnaround = sum_tat / n;
    m->avg_response   = sum_rt / n;
    for (int t = 0; t < 3; t++)
        m->avg_waiting_type[t] = type_n[t] ? type_wt[t] / type_n[t] : 0;

    m->context_switches = r->context_switches;
    m->total_time       = r->total_time;
    m->cpu_util         = 100.0 * r->busy_time / r->total_time;
    m->throughput       = 1000.0 * n / r->total_time;
    m->avg_quantum      = r->dispatches ? (double)r->sum_quantum / r->dispatches : 0;
}

void print_workload(const Process procs[], int n)
{
    printf("Initial sample processes:\n");
    printf("  %-4s %-10s %-8s %-11s %-8s %s\n",
           "PID", "Type", "Arrival", "Burst time", "I/O time", "CPU bursts");
    for (int i = 0; i < n; i++) {
        const Process *p = &procs[i];
        printf("  %-4s %-10s %-8d %-11d %-8d ", p->name, proc_type_str(p->type),
               p->arrival_time, process_total_cpu(p), process_total_io(p));
        for (int b = 0; b < p->n_cpu_bursts; b++)
            printf(b ? ", %d" : "%d", p->cpu_bursts[b]);
        printf("\n");
    }
    printf("\n");
}

void print_results(const Process procs[], int n, const SimConfig *cfg,
                   const SimResult *r, const Metrics *m)
{
    printf("\n  %-4s %-10s %-8s %-6s %-5s %-7s %-10s %-8s %s\n", "PID", "Type", "Arrival",
           "Burst", "I/O", "Finish", "Turnaround", "Waiting", "Response");
    for (int i = 0; i < n; i++) {
        const Process *p = &procs[i];
        printf("  %-4s %-10s %-8d %-6d %-5d %-7d %-10d %-8d %d\n",
               p->name, proc_type_str(p->type), p->arrival_time, process_total_cpu(p),
               process_total_io(p), p->finish_time, p->finish_time - p->arrival_time,
               p->waiting_time, p->first_run_time - p->arrival_time);
    }

    printf("\n  Average waiting time    : %.2f ms\n", m->avg_waiting);
    printf("  Average turnaround time : %.2f ms\n", m->avg_turnaround);
    printf("  Average response time   : %.2f ms\n", m->avg_response);
    printf("  Context switches        : %d (%d ms each)\n", m->context_switches, cfg->context_switch);
    printf("  CPU utilization         : %.2f %%\n", m->cpu_util);
    printf("  Throughput              : %.2f processes/s\n", m->throughput);

    if (cfg->dynamic) {
        printf("  Quantum increases       : %d\n", r->quantum_increases);
        printf("  Quantum decreases       : %d\n", r->quantum_decreases);
        printf("  Quantum range           : %d - %d ms\n", r->min_quantum, r->max_quantum);
        printf("  Average quantum         : %.2f ms\n", m->avg_quantum);
    }
}

static void cmp_row(const char *label, double st, double dy)
{
    double change = st != 0 ? 100.0 * (dy - st) / st : 0;
    printf("  %-26s %12.2f %12.2f %+9.1f%%\n", label, st, dy, change);
}

void print_comparison(const char *scenario, int cs, const Metrics *st, const Metrics *dy)
{
    printf("\n=== Workload: %s (context switch = %d ms) ===\n", scenario, cs);
    printf("  %-26s %12s %12s %10s\n", "Metric", "Static RR", "Dynamic RR", "Change");
    cmp_row("Avg waiting time (ms)",     st->avg_waiting,    dy->avg_waiting);
    cmp_row("  - CPU-bound",             st->avg_waiting_type[CPU_BOUND], dy->avg_waiting_type[CPU_BOUND]);
    cmp_row("  - I/O-bound",             st->avg_waiting_type[IO_BOUND],  dy->avg_waiting_type[IO_BOUND]);
    cmp_row("  - Mixed",                 st->avg_waiting_type[MIXED],     dy->avg_waiting_type[MIXED]);
    cmp_row("Avg turnaround time (ms)",  st->avg_turnaround, dy->avg_turnaround);
    cmp_row("Avg response time (ms)",    st->avg_response,   dy->avg_response);
    cmp_row("Context switches",          st->context_switches, dy->context_switches);
    cmp_row("CPU utilization (%)",       st->cpu_util,       dy->cpu_util);
    cmp_row("Throughput (proc/s)",       st->throughput,     dy->throughput);
    cmp_row("Total time (ms)",           st->total_time,     dy->total_time);
    cmp_row("Average quantum (ms)",      st->avg_quantum,    dy->avg_quantum);
}

void csv_header(FILE *f)
{
    fprintf(f, "scenario,algorithm,context_switch_ms,avg_waiting,avg_turnaround,avg_response,"
               "wait_cpu_bound,wait_io_bound,wait_mixed,context_switches,cpu_util,"
               "throughput_per_s,total_time,avg_quantum\n");
}

void csv_row(FILE *f, const char *scenario, const char *algo, int cs, const Metrics *m)
{
    fprintf(f, "%s,%s,%d,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%d,%.2f,%.3f,%d,%.2f\n",
            scenario, algo, cs, m->avg_waiting, m->avg_turnaround, m->avg_response,
            m->avg_waiting_type[CPU_BOUND], m->avg_waiting_type[IO_BOUND],
            m->avg_waiting_type[MIXED], m->context_switches, m->cpu_util,
            m->throughput, m->total_time, m->avg_quantum);
}
