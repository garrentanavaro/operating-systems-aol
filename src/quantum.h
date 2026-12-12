#ifndef QUANTUM_H
#define QUANTUM_H

#define QUANTUM_MIN 20
#define QUANTUM_MAX 400

typedef enum { ADJ_NONE, ADJ_INCREASE, ADJ_KEEP, ADJ_DECREASE } Adjustment;

double     cpu_usage(int used, int quantum);
Adjustment quantum_adjustment(double usage);
int        next_quantum(int quantum, Adjustment adj);
const char *adjustment_str(Adjustment adj, int prev, int next);

#endif
