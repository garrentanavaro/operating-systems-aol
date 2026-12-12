#ifndef _WIN32
#define _POSIX_C_SOURCE 199309L
#endif

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "display.h"

#ifdef _WIN32
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#else
#include <time.h>
#endif

#define MAX_EVENTS 8
#define EVENT_LEN  100
#define MAX_SLICES 10

#define RESET  "\033[0m"
#define BOLD   "\033[1m"
#define GREEN  "\033[1;32m"
#define YELLOW "\033[33m"
#define CYAN   "\033[36m"
#define GRAY   "\033[90m"

static char events[MAX_EVENTS][EVENT_LEN];
static int  event_count;

static char slices[MAX_SLICES][24];
static int  slice_count;

// the whole frame is built here first and written at once to avoid flicker
static char   buf[16384];
static size_t buf_len;

static void out(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int w = vsnprintf(buf + buf_len, sizeof buf - buf_len, fmt, ap);
    va_end(ap);
    if (w > 0) {
        buf_len += (size_t)w;
        if (buf_len >= sizeof buf)
            buf_len = sizeof buf - 1;
    }
}

static void endline(void)
{
    out("\033[K\n");
}

static const char *state_color(ProcState s)
{
    switch (s) {
    case STATE_RUNNING:    return GREEN;
    case STATE_READY:      return YELLOW;
    case STATE_WAITING:    return CYAN;
    case STATE_TERMINATED: return GRAY;
    default:               return "";
    }
}

void display_begin(void)
{
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    if (GetConsoleMode(h, &mode))
        SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif
    event_count = 0;
    slice_count = 0;
    printf("\033[2J\033[?25l");
    fflush(stdout);
}

void display_end(void)
{
    printf("\033[?25h\n");
    fflush(stdout);
}

void display_add_event(const char *text)
{
    if (event_count == MAX_EVENTS) {
        memmove(events[0], events[1], sizeof events[0] * (MAX_EVENTS - 1));
        event_count--;
    }
    snprintf(events[event_count++], EVENT_LEN, "%s", text);
}

void display_add_slice(const char *name, int len)
{
    if (slice_count == MAX_SLICES) {
        memmove(slices[0], slices[1], sizeof slices[0] * (MAX_SLICES - 1));
        slice_count--;
    }
    snprintf(slices[slice_count++], sizeof slices[0], "%s %d", name, len);
}

void display_draw(const Frame *f)
{
    buf_len = 0;
    out("\033[H");

    out(BOLD "=== %s ===" RESET "    Time: %d ms",
        f->dynamic ? "Dynamic Quantum Round Robin" : "Static Round Robin", f->now);
    endline();
    endline();

    out(BOLD "  %-4s %-10s %-8s %-6s %-10s %-11s %-9s %s" RESET,
        "PID", "Type", "Arrival", "Burst", "Remaining", "State", "CPU used", "Waiting");
    endline();
    for (int i = 0; i < f->n; i++) {
        const Process *p = &f->procs[i];
        int remaining = process_total_cpu(p) - p->cpu_time_used;
        out("  %-4s %-10s %-8d %-6d %-10d %s%-11s" RESET " %-9d %d",
            p->name, proc_type_str(p->type), p->arrival_time, process_total_cpu(p),
            remaining, state_color(p->state), proc_state_str(p->state),
            p->cpu_time_used, p->waiting_time);
        if (p->state == STATE_WAITING)
            out(CYAN "  (I/O until %d)" RESET, p->io_done_at);
        endline();
    }
    endline();

    if (f->running >= 0) {
        const Process *p = &f->procs[f->running];
        out("  Running           : " GREEN "%s" RESET " (%s), up to %d ms",
            p->name, proc_type_str(p->type), f->quantum);
    } else {
        out("  Running           : -");
    }
    endline();

    out("  Ready queue       : ");
    if (queue_is_empty(f->ready))
        out("(empty)");
    for (int i = 0; i < f->ready->count; i++)
        out("%s ", f->procs[queue_peek_at(f->ready, i)].name);
    endline();
    endline();

    out("  Current Quantum   : " BOLD "%d ms" RESET, f->quantum);
    endline();
    if (f->prev_quantum > 0)
        out("  Previous Quantum  : %d ms", f->prev_quantum);
    else
        out("  Previous Quantum  : -");
    endline();
    if (f->usage >= 0)
        out("  CPU Utilization   : %.1f %% (last slice)", f->usage);
    else
        out("  CPU Utilization   : -");
    endline();
    if (f->dynamic)
        out("  Quantum Adjustment: %s", adjustment_str(f->adj, f->prev_quantum, f->quantum));
    else
        out("  Quantum Adjustment: none (static quantum)");
    endline();
    endline();

    const SimResult *r = f->res;
    out("  Overall CPU util  : %.1f %%   Context switches: %d   Idle: %d ms",
        f->now > 0 ? 100.0 * r->busy_time / f->now : 0.0, r->context_switches, r->idle_time);
    endline();
    endline();

    out("  Gantt (recent): ");
    for (int i = 0; i < slice_count; i++)
        out("|%s", slices[i]);
    if (slice_count)
        out("|");
    endline();
    endline();

    out(BOLD "  Recent events:" RESET);
    endline();
    for (int i = 0; i < MAX_EVENTS; i++) {
        if (i < event_count)
            out("    %s", events[i]);
        endline();
    }

    out("\033[J");
    fwrite(buf, 1, buf_len, stdout);
    fflush(stdout);
}

void display_pause(int ms)
{
    if (ms <= 0)
        return;
#ifdef _WIN32
    Sleep((DWORD)ms);
#else
    struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
    nanosleep(&ts, NULL);
#endif
}
