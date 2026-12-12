#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "process.h"
#include "scheduler.h"
#include "metrics.h"

#define INITIAL_QUANTUM 100
#define CONTEXT_SWITCH  2
#define DISPLAY_DELAY   500
#define CSV_FILE        "results.csv"

static const int cs_values[] = {0, 2, 5, 10};
#define N_CS ((int)(sizeof cs_values / sizeof cs_values[0]))

static int read_choice(const char *prompt, int lo, int hi)
{
    int c;
    printf("%s", prompt);
    if (scanf("%d", &c) != 1 || c < lo || c > hi)
        return -1;
    return c;
}

static void simulate(int scenario, int dynamic, int cs, Process procs[], int *n,
                     SimResult *res, Metrics *m)
{
    SimConfig cfg = {
        .dynamic         = dynamic,
        .initial_quantum = INITIAL_QUANTUM,
        .context_switch  = cs,
    };
    *n = load_workload(scenario, procs);
    run_simulation(procs, *n, &cfg, res);
    compute_metrics(procs, *n, res, m);
}

static void run_comparison(int cs)
{
    Process   procs[MAX_PROCESSES];
    SimResult res;
    Metrics   st[N_SCENARIOS][N_CS], dy[N_SCENARIOS][N_CS];
    Metrics   st_main, dy_main;
    int       n;

    for (int s = 0; s < N_SCENARIOS; s++) {
        simulate(s, 0, cs, procs, &n, &res, &st_main);
        simulate(s, 1, cs, procs, &n, &res, &dy_main);
        print_comparison(scenario_name(s), cs, &st_main, &dy_main);

        for (int c = 0; c < N_CS; c++) {
            simulate(s, 0, cs_values[c], procs, &n, &res, &st[s][c]);
            simulate(s, 1, cs_values[c], procs, &n, &res, &dy[s][c]);
        }
    }

    printf("\n=== Effect of context switch cost ===\n");
    printf("  %-10s %-7s %13s %13s %13s %13s\n", "Workload", "CS(ms)",
           "Static WT", "Dynamic WT", "Static TAT", "Dynamic TAT");
    for (int s = 0; s < N_SCENARIOS; s++)
        for (int c = 0; c < N_CS; c++)
            printf("  %-10s %-7d %13.2f %13.2f %13.2f %13.2f\n", scenario_name(s), cs_values[c],
                   st[s][c].avg_waiting, dy[s][c].avg_waiting,
                   st[s][c].avg_turnaround, dy[s][c].avg_turnaround);

    FILE *f = fopen(CSV_FILE, "w");
    if (!f) {
        printf("\nCould not write %s\n", CSV_FILE);
        return;
    }
    csv_header(f);
    for (int s = 0; s < N_SCENARIOS; s++)
        for (int c = 0; c < N_CS; c++) {
            csv_row(f, scenario_name(s), "static",  cs_values[c], &st[s][c]);
            csv_row(f, scenario_name(s), "dynamic", cs_values[c], &dy[s][c]);
        }
    fclose(f);
    printf("\nResults saved to %s\n", CSV_FILE);
}

static void run_single(int dynamic, int scenario, int cs, int log_mode, int delay)
{
    Process   procs[MAX_PROCESSES];
    SimResult res;
    Metrics   m;
    int n = load_workload(scenario, procs);

    SimConfig cfg = {
        .dynamic         = dynamic,
        .initial_quantum = INITIAL_QUANTUM,
        .context_switch  = cs,
        .verbose         = log_mode,
        .display         = !log_mode,
        .delay_ms        = delay,
    };

    if (log_mode) {
        printf("\n--- %s, workload: %s ---\n\n",
               dynamic ? "Dynamic Quantum Round Robin" : "Static Round Robin",
               scenario_name(scenario));
        print_workload(procs, n);
    }

    run_simulation(procs, n, &cfg, &res);
    compute_metrics(procs, n, &res, &m);

    printf("\n--- Final results ---\n");
    print_results(procs, n, &cfg, &res, &m);
}

// usage: simulator [--log] [--delay ms] [--cs ms]
//   --log    print a text log instead of the real-time screen
//   --delay  pause between screen updates (default 500 ms)
//   --cs     context switch cost (default 2 ms)
int main(int argc, char *argv[])
{
    int log_mode = 0;
    int delay    = DISPLAY_DELAY;
    int cs       = CONTEXT_SWITCH;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--log") == 0)
            log_mode = 1;
        else if (strcmp(argv[i], "--delay") == 0 && i + 1 < argc)
            delay = atoi(argv[++i]);
        else if (strcmp(argv[i], "--cs") == 0 && i + 1 < argc)
            cs = atoi(argv[++i]);
    }

    printf("=== Time-Sharing Simulator ===\n");
    printf("1. Static Round Robin (q = %d ms)\n", INITIAL_QUANTUM);
    printf("2. Dynamic Quantum Round Robin\n");
    printf("3. Compare Static vs Dynamic (all workloads)\n");
    int mode = read_choice("Choose: ", 1, 3);
    if (mode < 0) {
        printf("Invalid choice.\n");
        return 1;
    }

    if (mode == 3) {
        run_comparison(cs);
        return 0;
    }

    printf("\nWorkload:\n");
    for (int s = 0; s < N_SCENARIOS; s++)
        printf("%d. %s\n", s + 1, scenario_name(s));
    int scenario = read_choice("Choose: ", 1, N_SCENARIOS);
    if (scenario < 0) {
        printf("Invalid choice.\n");
        return 1;
    }

    run_single(mode == 2, scenario - 1, cs, log_mode, delay);
    return 0;
}
