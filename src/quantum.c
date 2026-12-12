#include "quantum.h"

// percentage of the given quantum the process actually used
double cpu_usage(int used, int quantum)
{
    return 100.0 * used / quantum;
}

Adjustment quantum_adjustment(double usage)
{
    if (usage < 40.0)
        return ADJ_INCREASE;
    if (usage > 80.0)
        return ADJ_DECREASE;
    return ADJ_KEEP;
}

int next_quantum(int quantum, Adjustment adj)
{
    int q = quantum;

    if (adj == ADJ_INCREASE)
        q = (quantum * 12 + 5) / 10;   // +20%, rounded
    else if (adj == ADJ_DECREASE)
        q = (quantum * 8 + 5) / 10;    // -20%, rounded

    if (q < QUANTUM_MIN) q = QUANTUM_MIN;
    if (q > QUANTUM_MAX) q = QUANTUM_MAX;
    return q;
}

const char *adjustment_str(Adjustment adj)
{
    switch (adj) {
    case ADJ_INCREASE: return "+20% (low usage)";
    case ADJ_KEEP:     return "no change";
    case ADJ_DECREASE: return "-20% (high usage)";
    default:           return "-";
    }
}
