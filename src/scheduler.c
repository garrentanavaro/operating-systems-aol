#include <stdio.h>
#include <string.h>
#include "scheduler.h"
#include "queue.h"

/* Masukkan ke ready queue semua proses yang sudah tiba sampai waktu `now`.
 * *next menunjuk proses berikutnya (dalam urutan arrival) yang belum tiba. */
static void admit_arrivals(Process procs[], int n, int *next, int now, Queue *ready)
{
    while (*next < n && procs[*next].arrival_time <= now) {
        procs[*next].state = STATE_READY;
        queue_push(ready, *next);
        (*next)++;
    }
}

void run_simulation(Process procs[], int n, const SimConfig *cfg, SimResult *res)
{
    Queue ready;
    queue_init(&ready);
    memset(res, 0, sizeof *res);

    for (int i = 0; i < n; i++)
        process_reset(&procs[i]);

    int now           = 0;
    int next_arrival  = 0;   /* indeks proses berikutnya yang belum tiba */
    int finished      = 0;
    int last_running  = -1;  /* indeks proses yang terakhir memakai CPU   */
    int quantum       = cfg->initial_quantum;

    while (finished < n) {
        admit_arrivals(procs, n, &next_arrival, now, &ready);

        /* CPU menganggur: lompat ke kedatangan proses berikutnya.
         * TODO Tahap 2: juga lompat ke saat I/O tercepat selesai. */
        if (queue_is_empty(&ready)) {
            int t = procs[next_arrival].arrival_time;
            res->idle_time += t - now;
            if (cfg->verbose)
                printf("[t=%5d -> %5d] CPU idle\n", now, t);
            now = t;
            continue;
        }

        int idx = queue_pop(&ready);
        Process *p = &procs[idx];

        /* Context switch hanya terjadi jika prosesnya berbeda dari sebelumnya. */
        if (last_running != -1 && last_running != idx) {
            res->context_switches++;
            res->switch_time += cfg->context_switch;
            now += cfg->context_switch;
        }
        res->dispatches++;

        p->state = STATE_RUNNING;
        if (p->first_run_time < 0)
            p->first_run_time = now;

        /* Jalankan sampai quantum habis atau burst CPU selesai. */
        int run = p->remaining_in_burst < quantum ? p->remaining_in_burst : quantum;
        int start = now;
        now                   += run;
        p->remaining_in_burst -= run;
        p->cpu_time_used      += run;
        res->busy_time        += run;
        last_running           = idx;

        /* Proses yang tiba selama burst ini masuk antrean lebih dulu
         * daripada proses yang baru saja di-preempt (konvensi RR umum). */
        admit_arrivals(procs, n, &next_arrival, now, &ready);

        if (cfg->verbose)
            printf("[t=%5d -> %5d] %-3s %-9s ran %4d ms (q=%d)  remaining %4d\n",
                   start, now, p->name, proc_type_str(p->type), run, quantum,
                   p->remaining_in_burst);

        if (p->remaining_in_burst == 0) {
            /* TODO Tahap 2: kalau masih ada burst berikutnya, pindah ke
             * STATE_WAITING dengan io_remaining = io_bursts[cur_burst]. */
            p->state       = STATE_TERMINATED;
            p->finish_time = now;
            finished++;
        } else {
            p->state = STATE_READY;
            queue_push(&ready, idx);
        }

        /* TODO Tahap 3 (dynamic quantum):
         *   if (cfg->dynamic) {
         *       double usage = 100.0 * run / quantum;
         *       quantum = next_quantum(quantum, usage);   // di quantum.c
         *   }
         * TODO Tahap 4: panggil fungsi tampilan real-time di sini. */
    }

    res->total_time = now;
}
