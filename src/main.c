#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "process.h"
#include "scheduler.h"
#include "metrics.h"

#define INITIAL_QUANTUM 100
#define CONTEXT_SWITCH  2
#define DISPLAY_DELAY   500

static int read_choice(const char *prompt, int lo, int hi)
{
    int c;
    printf("%s", prompt);
    if (scanf("%d", &c) != 1 || c < lo || c > hi)
        return -1;
    return c;
}

static void run_comparison(void)
{
    Process   procs[MAX_PROCESSES];
    SimResult res;
    Metrics   st, dy;

    for (int s = 0; s < N_SCENARIOS; s++) {
        SimConfig cfg = {
            .initial_quantum = INITIAL_QUANTUM,
            .context_switch  = CONTEXT_SWITCH,
        };
        int n = load_workload(s, procs);

        cfg.dynamic = 0;
        run_simulation(procs, n, &cfg, &res);
        compute_metrics(procs, n, &res, &st);

        cfg.dynamic = 1;
        run_simulation(procs, n, &cfg, &res);
        compute_metrics(procs, n, &res, &dy);

        print_comparison(scenario_name(s), CONTEXT_SWITCH, &st, &dy);
    }
}

static void run_single(int dynamic, int scenario, int delay)
{
    Process   procs[MAX_PROCESSES];
    SimResult res;
    Metrics   m;
    int n = load_workload(scenario, procs);

    SimConfig cfg = {
        .dynamic         = dynamic,
        .initial_quantum = INITIAL_QUANTUM,
        .context_switch  = CONTEXT_SWITCH,
        .display         = 1,
        .delay_ms        = delay,
    };

    run_simulation(procs, n, &cfg, &res);
    compute_metrics(procs, n, &res, &m);

    printf("\n--- Final results ---\n");
    print_results(procs, n, &cfg, &res, &m);
}

// usage: simulator [--delay ms]
//   --delay  pause between screen updates (default 500 ms)
int main(int argc, char *argv[])
{
    int delay = DISPLAY_DELAY;

    for (int i = 1; i < argc; i++)
        if (strcmp(argv[i], "--delay") == 0 && i + 1 < argc)
            delay = atoi(argv[++i]);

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
        run_comparison();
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

    run_single(mode == 2, scenario - 1, delay);
    return 0;
}
