# Dynamic Quantum Time-Sharing Simulator

Operating Systems AoL project. Simulates round robin scheduling where the quantum changes based on CPU usage, then compares it with normal round robin (fixed quantum).

Quantum rules (starts at 100 ms):
- CPU usage < 40% -> quantum +20%
- CPU usage 40-80% -> no change
- CPU usage > 80% -> quantum -20%

CPU usage = time the process ran / quantum given. Quantum is limited to 20-400 ms.

## Build

```
make
```

or `build.bat` if you don't have make.

## Run

```
simulator.exe
```

Menu:
1. Static Round Robin
2. Dynamic Quantum Round Robin
3. Compare both (all workloads, saves results.csv)

Options:
- `--delay 200` : display speed in ms (default 500)
- `--cs 5` : context switch cost in ms (default 2)
- `--log` : text log instead of the live display

Make the terminal window big enough, otherwise the display gets cut off.

## Files

- `src/process.c` - process struct and sample workloads (CPU-bound, I/O-bound, mixed)
- `src/queue.c` - ready queue
- `src/scheduler.c` - round robin simulation
- `src/quantum.c` - CPU usage and quantum adjustment
- `src/display.c` - live console display
- `src/metrics.c` - results, comparison table, CSV
- `docs/ANALYSIS.md` - analysis of the results

## Result

Dynamic quantum is not always better. It helps I/O-bound processes in the mixed workload, but it's worse in the CPU-heavy and I/O-heavy workloads once context switch cost is included. Details in [docs/ANALYSIS.md](docs/ANALYSIS.md).
