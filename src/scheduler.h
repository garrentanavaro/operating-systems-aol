#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "process.h"

typedef struct {
    int dynamic;          /* 0 = Static RR, 1 = Dynamic RR (Tahap 3)          */
    int initial_quantum;  /* ms, sesuai soal: 100                              */
    int context_switch;   /* biaya context switch dalam ms (0 = diabaikan)     */
    int verbose;          /* 1 = cetak log setiap kali proses dijalankan       */
} SimConfig;

typedef struct {
    int total_time;        /* waktu saat proses terakhir selesai               */
    int busy_time;         /* waktu CPU benar-benar menjalankan proses         */
    int idle_time;         /* waktu CPU menganggur (ready queue kosong)        */
    int switch_time;       /* total waktu habis untuk context switch           */
    int context_switches;  /* jumlah perpindahan proses                        */
    int dispatches;        /* jumlah kali scheduler memberi CPU ke proses      */
} SimResult;

/* Jalankan simulasi Round Robin. procs harus terurut berdasarkan arrival_time.
 * Setiap proses di-reset di awal, jadi workload yang sama bisa dipakai ulang. */
void run_simulation(Process procs[], int n, const SimConfig *cfg, SimResult *res);

#endif
