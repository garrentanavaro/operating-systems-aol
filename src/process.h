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

    // CPU[0], IO[0], CPU[1], IO[1], ..., CPU[n-1]
    int       cpu_bursts[MAX_BURSTS];
    int       io_bursts[MAX_BURSTS];
    int       n_cpu_bursts;

    ProcState state;
    int       cur_burst;
    int       remaining_in_burst;
    int       io_done_at;         // time the current I/O finishes
    int       ready_since;        // time the process last entered the ready queue

    int       cpu_time_used;
    int       waiting_time;       // total time spent in the ready queue
    int       first_run_time;     // -1 = never ran
    int       finish_time;
} Process;

const char *proc_type_str(ProcType t);
const char *proc_state_str(ProcState s);

int  process_total_cpu(const Process *p);
int  process_total_io(const Process *p);
void process_reset(Process *p);
#define N_SCENARIOS 3

const char *scenario_name(int s);
int  load_workload(int s, Process procs[]);   // procs sorted by arrival

#endif
