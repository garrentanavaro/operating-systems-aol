#ifndef PROCESS_H
#define PROCESS_H

#define MAX_PROCESSES 16
#define MAX_BURSTS    16
#define NAME_LEN      8

typedef enum { CPU_BOUND, IO_BOUND, MIXED } ProcType;

typedef enum { STATE_NEW, STATE_READY, STATE_RUNNING, STATE_WAITING, STATE_TERMINATED } ProcState;

typedef struct {
    int       pid;
    char      name[NAME_LEN];
    ProcType  type;
    int       arrival_time;

    /* Pola burst: CPU[0], IO[0], CPU[1], IO[1], ..., CPU[n-1].
     * Tahap 1 hanya memakai 1 burst CPU tanpa I/O (n_cpu_bursts = 1).
     * Tahap 2 akan mengisi io_bursts dan menjalankannya di scheduler. */
    int       cpu_bursts[MAX_BURSTS];
    int       io_bursts[MAX_BURSTS];
    int       n_cpu_bursts;

    /* Status saat simulasi berjalan */
    ProcState state;
    int       cur_burst;          /* indeks burst CPU yang sedang dikerjakan */
    int       remaining_in_burst; /* sisa ms burst CPU saat ini              */
    int       io_remaining;       /* sisa ms I/O (dipakai Tahap 2)           */

    /* Metrik */
    int       cpu_time_used;      /* total ms yang sudah dijalankan di CPU   */
    int       first_run_time;     /* -1 kalau belum pernah jalan             */
    int       finish_time;
} Process;

const char *proc_type_str(ProcType t);
const char *proc_state_str(ProcState s);

/* Total seluruh burst CPU proses (kolom "Burst time" di tampilan). */
int  process_total_cpu(const Process *p);

/* Kembalikan proses ke kondisi awal sebelum simulasi (agar workload yang sama
 * bisa dijalankan ulang untuk Static RR dan Dynamic RR). */
void process_reset(Process *p);

/* Isi array dengan workload contoh. Mengembalikan jumlah proses.
 * Array diurutkan berdasarkan arrival_time. */
int  load_sample_workload(Process procs[]);

#endif
