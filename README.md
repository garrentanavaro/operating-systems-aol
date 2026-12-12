# Dynamic Quantum Time-Sharing Simulator

A C program that simulates a time-sharing (round robin) CPU scheduler whose time quantum changes based on CPU usage, and compares it with traditional round robin.

## How the dynamic quantum works

- The initial quantum is 100 ms.
- After each time slice, the CPU usage of that slice is calculated (time used ÷ quantum given) and the quantum for the next process is adjusted:
  - usage < 40%: quantum +20% (low CPU utilization)
  - usage 40–80%: quantum unchanged
  - usage > 80%: quantum −20% (high CPU utilization)
- The quantum stays between 20 ms and 400 ms.

## Features

- Sample CPU-bound, I/O-bound and mixed processes that alternate between CPU and I/O bursts
- Three workloads: Mixed, CPU-heavy and I/O-heavy
- Real-time console display showing:
  - every process with its type, burst time, remaining time, state, CPU time used and waiting time
  - running process and ready queue
  - current quantum, previous quantum, CPU utilization and quantum adjustment
  - recent Gantt chart and event log
- Final results: waiting, turnaround and response time, context switches, CPU utilization and throughput
- Comparison mode: static vs dynamic round robin on all workloads, with results saved to `results.csv`

## Build

Requires GCC (for example MinGW on Windows).

```
make
```

or, without make:

```
build.bat
```

## Run

```
simulator.exe [--delay ms] [--cs ms] [--log]
```

| Option | Description |
|---|---|
| `--delay ms` | pause between screen updates, default 500 |
| `--cs ms` | context switch cost, default 2 |
| `--log` | print a text log instead of the real-time display |

Menu:

1. Static Round Robin (q = 100 ms)
2. Dynamic Quantum Round Robin
3. Compare Static vs Dynamic (all workloads)

For options 1 and 2 you then choose the workload. Use a maximized terminal window so the whole display fits on the screen.

## Project structure

```
src/
  main.c        menu, single run and comparison mode
  process.c/.h  process model and sample workloads
  queue.c/.h    ready queue
  scheduler.c/.h round robin simulation
  quantum.c/.h  CPU usage and quantum adjustment rules
  display.c/.h  real-time console display
  metrics.c/.h  metrics, comparison table and CSV export
docs/
  ANALYSIS.md   result analysis
  images/       charts used in the analysis
```

## Results

Dynamic quantum does not always beat traditional round robin. It helps I/O-bound processes in a mixed workload when context switches are cheap, but it is worse for CPU-heavy workloads with a real context switch cost and for I/O-heavy workloads. See [docs/ANALYSIS.md](docs/ANALYSIS.md) for the full analysis.
