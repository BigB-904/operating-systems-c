// CPU scheduling: which ready process gets the CPU next?
// Simulates FCFS, SJF, SRTF, Priority and Round Robin on the same workload and
// prints a Gantt chart plus completion, turnaround and waiting times.
//   Turnaround time = completion time - arrival time
//   Waiting time    = turnaround time - burst time
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define N 5
#define MAX_SLICES 128

typedef struct {
    const char *name;
    int arrival, burst, priority;  // lower priority number = more important
} Process;

typedef struct {
    int process;  // index into procs, or -1 when the CPU is idle
    int start, end;
} Slice;

typedef enum { BY_ARRIVAL, BY_BURST, BY_PRIORITY } Rule;

static const Process procs[N] = {
    {"P1", 0, 8, 3},
    {"P2", 1, 4, 1},
    {"P3", 2, 9, 4},
    {"P4", 3, 5, 2},
    {"P5", 4, 2, 5},
};

static Slice gantt[MAX_SLICES];
static int sliceCount;
static int completion[N];

static void reset(void) {
    sliceCount = 0;
    memset(completion, 0, sizeof completion);
}

static void addSlice(int p, int start, int end) {
    if (sliceCount > 0 && gantt[sliceCount - 1].process == p && gantt[sliceCount - 1].end == start) {
        gantt[sliceCount - 1].end = end;  // same process keeps running: extend the last slice
        return;
    }
    gantt[sliceCount++] = (Slice){p, start, end};
}

static int nextArrivalAfter(int time, const bool *ignore) {
    int next = -1;
    for (int i = 0; i < N; i++)
        if (!ignore[i] && procs[i].arrival > time && (next == -1 || procs[i].arrival < next)) next = procs[i].arrival;
    return next;
}

static void printResults(const char *title) {
    printf("\n=== %s ===\n  ", title);
    for (int i = 0; i < sliceCount; i++) printf("| %-4s", gantt[i].process < 0 ? "idle" : procs[gantt[i].process].name);
    printf("|\n  ");
    for (int i = 0; i < sliceCount; i++) printf("%-6d", gantt[i].start);
    printf("%d\n\n", gantt[sliceCount - 1].end);

    printf("  %-4s %10s %10s %7s\n", "", "Completion", "Turnaround", "Waiting");
    double totalTurnaround = 0, totalWaiting = 0;
    for (int i = 0; i < N; i++) {
        int turnaround = completion[i] - procs[i].arrival;
        int waiting = turnaround - procs[i].burst;
        totalTurnaround += turnaround;
        totalWaiting += waiting;
        printf("  %-4s %10d %10d %7d\n", procs[i].name, completion[i], turnaround, waiting);
    }
    printf("  Average turnaround: %.2f   Average waiting: %.2f\n", totalTurnaround / N, totalWaiting / N);
}

// Non-preemptive scheduling: choose the best ready process by `rule` and run it to completion.
static void nonPreemptive(Rule rule) {
    reset();
    bool done[N] = {false};
    int time = 0;
    for (int finished = 0; finished < N;) {
        int pick = -1;
        for (int i = 0; i < N; i++) {
            if (done[i] || procs[i].arrival > time) continue;
            int key = rule == BY_ARRIVAL ? procs[i].arrival : rule == BY_BURST ? procs[i].burst : procs[i].priority;
            int best = pick < 0 ? 0
                     : rule == BY_ARRIVAL ? procs[pick].arrival
                     : rule == BY_BURST   ? procs[pick].burst
                                          : procs[pick].priority;
            if (pick == -1 || key < best) pick = i;  // ties keep the earlier arrival
        }
        if (pick == -1) {  // nothing has arrived yet: the CPU idles
            int next = nextArrivalAfter(time, done);
            addSlice(-1, time, next);
            time = next;
            continue;
        }
        addSlice(pick, time, time + procs[pick].burst);
        time += procs[pick].burst;
        completion[pick] = time;
        done[pick] = true;
        finished++;
    }
}

// Shortest Remaining Time First: preemptive SJF, re-evaluated every time unit.
static void shortestRemainingTimeFirst(void) {
    reset();
    int remaining[N];
    for (int i = 0; i < N; i++) remaining[i] = procs[i].burst;
    for (int time = 0, finished = 0; finished < N; time++) {
        int pick = -1;
        for (int i = 0; i < N; i++) {
            if (remaining[i] == 0 || procs[i].arrival > time) continue;
            if (pick == -1 || remaining[i] < remaining[pick]) pick = i;
        }
        addSlice(pick, time, time + 1);
        if (pick != -1 && --remaining[pick] == 0) {
            completion[pick] = time + 1;
            finished++;
        }
    }
}

static void admitArrivals(int time, bool *queued, int *queue, int *tail) {
    for (int i = 0; i < N; i++) {
        if (!queued[i] && procs[i].arrival <= time) {
            queue[(*tail)++] = i;
            queued[i] = true;
        }
    }
}

// Round Robin: each process runs for at most one time quantum, then goes to
// the back of the ready queue. Fair and responsive, at the cost of more switches.
static void roundRobin(int quantum) {
    reset();
    int remaining[N], queue[MAX_SLICES], head = 0, tail = 0;
    bool queued[N] = {false};
    for (int i = 0; i < N; i++) remaining[i] = procs[i].burst;

    int time = 0, finished = 0;
    admitArrivals(time, queued, queue, &tail);
    while (finished < N) {
        if (head == tail) {  // ready queue empty: idle until the next arrival
            int next = nextArrivalAfter(time, queued);
            addSlice(-1, time, next);
            time = next;
            admitArrivals(time, queued, queue, &tail);
            continue;
        }
        int p = queue[head++];
        int run = remaining[p] < quantum ? remaining[p] : quantum;
        addSlice(p, time, time + run);
        time += run;
        remaining[p] -= run;
        admitArrivals(time, queued, queue, &tail);  // new arrivals queue up before the preempted process
        if (remaining[p] > 0) {
            queue[tail++] = p;
        } else {
            completion[p] = time;
            finished++;
        }
    }
}

int main(void) {
    printf("Workload:\n  %-4s %7s %5s %8s\n", "", "Arrival", "Burst", "Priority");
    for (int i = 0; i < N; i++)
        printf("  %-4s %7d %5d %8d\n", procs[i].name, procs[i].arrival, procs[i].burst, procs[i].priority);

    nonPreemptive(BY_ARRIVAL);
    printResults("First Come, First Served (FCFS)");

    nonPreemptive(BY_BURST);
    printResults("Shortest Job First (SJF, non-preemptive)");

    shortestRemainingTimeFirst();
    printResults("Shortest Remaining Time First (SRTF, preemptive)");

    nonPreemptive(BY_PRIORITY);
    printResults("Priority (non-preemptive, lower number = higher priority)");

    roundRobin(3);
    printResults("Round Robin (quantum = 3)");

    printf("\nSRTF gives the lowest average waiting time but needs to know burst times in advance;\n"
           "Round Robin is what interactive systems build on, because no process waits too long.\n");
    return 0;
}
