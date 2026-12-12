# Analysis: Dynamic Quantum vs Traditional Round Robin

## 1. Simulation setup

The program simulates a single-CPU time-sharing system with a virtual clock (in ms), so every run with the same workload gives the same result.

**Scheduling rules**

- Initial quantum: 100 ms.
- After every time slice, the CPU usage of that slice is calculated and the quantum for the next process is adjusted:
  - usage < 40% → quantum +20%
  - 40% ≤ usage ≤ 80% → quantum unchanged
  - usage > 80% → quantum −20%
- Static RR uses the same code with the adjustment turned off (quantum always 100 ms).

**Assumptions**

| Item | Choice |
|---|---|
| CPU usage of a slice | time the process actually ran ÷ quantum given × 100% |
| Quantum limits | 20 ms minimum, 400 ms maximum |
| Context switch cost | 2 ms by default (also tested with 0, 5 and 10 ms) |
| Context switch counted when | the CPU moves to a different process |
| I/O | every process has its own I/O device, so I/O of different processes can overlap |
| Ready queue order | processes that arrive or finish I/O during a slice are queued before the preempted process |

**Metrics**

- Waiting time: total time a process spends in the ready queue (includes context switch time before it runs).
- Turnaround time: finish time − arrival time. For every process, turnaround = CPU burst + I/O time + waiting time.
- Response time: first time on the CPU − arrival time.
- CPU utilization: time the CPU runs processes ÷ total time.
- Throughput: processes completed per second.

**Workloads**

Each workload has 6 processes. Every process alternates between CPU bursts and I/O bursts.

| Workload | Processes |
|---|---|
| Mixed | 2 CPU-bound, 2 I/O-bound, 2 mixed |
| CPU-heavy | 4 CPU-bound, 1 mixed, 1 I/O-bound |
| I/O-heavy | 4 I/O-bound, 1 mixed, 1 CPU-bound |

- CPU-bound: long CPU bursts (300–600 ms), short and rare I/O.
- I/O-bound: short CPU bursts (5–25 ms), long and frequent I/O.
- Mixed: medium CPU bursts (60–140 ms) and medium I/O.

## 2. Results (context switch = 2 ms)

| Metric | Mixed: Static | Mixed: Dynamic | CPU-heavy: Static | CPU-heavy: Dynamic | I/O-heavy: Static | I/O-heavy: Dynamic |
|---|---|---|---|---|---|---|
| Avg waiting time (ms) | 1292.17 | **1140.83** | **1937.50** | 1999.67 | **443.83** | 716.33 |
| Avg turnaround time (ms) | 1860.50 | **1709.17** | **2591.67** | 2653.83 | **841.33** | 1113.83 |
| Avg response time (ms) | 147.00 | **133.00** | 212.00 | **143.33** | 20.00 | 20.00 |
| Context switches | **34** | 101 | **36** | 156 | 25 | **23** |
| CPU utilization (%) | **97.40** | 92.66 | **97.47** | 91.91 | **94.65** | 94.50 |
| Throughput (proc/s) | **2.29** | 2.18 | **1.65** | 1.56 | **4.79** | 4.78 |
| Average quantum (ms) | 100.00 | 25.32 | 100.00 | 21.63 | 100.00 | 311.54 |

The better value in each pair is in bold. The full results for all context switch costs are in `results.csv` (menu option 3).

![Average waiting time per workload](images/waiting_by_workload.png)

## 3. Observations

### 3.1 The quantum moves to one extreme

![Quantum over time](images/quantum_over_time.png)

- **Mixed and CPU-heavy:** CPU-bound and mixed processes almost always use the whole quantum (usage 100%), so the quantum keeps dropping by 20% until it reaches the 20 ms minimum. I/O-bound processes sometimes raise it a little, but the next CPU-bound process brings it straight back down.
- **I/O-heavy:** most slices are short I/O-bound bursts with low usage, so the quantum keeps growing until it reaches the 400 ms maximum.

The quantum does not settle near 100 ms. It goes to whichever limit the dominant process type pushes it to.

### 3.2 Who gains and who loses

![Waiting time by process type](images/waiting_by_type.png)

- With a small quantum (Mixed and CPU-heavy workloads), **I/O-bound processes gain the most**. Their waiting time drops by 45% (Mixed) and 64% (CPU-heavy), because they get the CPU back quickly after their I/O finishes.
- **CPU-bound processes lose.** They are preempted every 20 ms, wait through more rounds and pay more context switches. Their waiting time rises by 12–14%.
- In the I/O-heavy workload it is the other way around. With a 400 ms quantum, the single CPU-bound process runs for a long time without interruption. Its waiting time drops by 19%, while I/O-bound processes wait 76% longer and mixed processes 89% longer.

### 3.3 Context switch cost decides the result

![Effect of context switch cost](images/context_switch_effect.png)

- A smaller quantum means many more context switches: 101 vs 34 in Mixed and 156 vs 36 in CPU-heavy. Each one wastes CPU time, which is why CPU utilization drops by about 5%.
- **Mixed:** dynamic RR has lower turnaround when context switches cost 0–5 ms, but becomes worse at 10 ms.
- **CPU-heavy:** dynamic RR is only better when context switches are free (0 ms). From 2 ms on it is worse, and the gap grows with the cost.
- **I/O-heavy:** dynamic RR is worse at every cost. The problem here is the large quantum, not context switch overhead.

### 3.4 Why the rule can backfire

The quantum is calculated from the usage of the **previous** process but given to the **next** process, which may be a completely different type. For example, in the I/O-heavy workload a run of I/O-bound processes pushes the quantum up to 400 ms, and the CPU-bound process that comes next gets that entire 400 ms. In the Mixed workload the opposite happens: CPU-bound processes push the quantum down to 20 ms, and the 20 ms limit becomes the quantum for everyone.

## 4. Conclusion

Dynamic quantum adjustment does **not** always perform better than traditional round robin. The result depends on the workload and on the context switch cost:

| Situation | Better choice |
|---|---|
| Mixed workload, cheap context switch (≤ 5 ms) | Dynamic RR: lower waiting, turnaround and response time |
| Interactive / I/O-bound processes mixed with CPU-bound ones | Dynamic RR: I/O-bound processes respond much faster |
| CPU-heavy workload with a real context switch cost | Static RR: fewer context switches, higher CPU utilization |
| I/O-heavy workload | Static RR: dynamic RR grows the quantum too much |

Throughput and CPU utilization were never better with dynamic RR, because the dynamic quantum either adds context switches or hands a long quantum to the wrong process.

**Possible improvements**

1. **Keep a quantum per process instead of one global quantum.** Each process would be adjusted based on its own CPU usage, so I/O-bound and CPU-bound processes do not affect each other.
2. **Use a narrower range** (for example 50–200 ms) to stop the quantum from reaching extreme values.
3. **Smooth the usage**, for example by averaging the last few slices instead of reacting to a single slice.
4. **Take the context switch cost into account**, for example by never letting the quantum get close to the context switch time.
