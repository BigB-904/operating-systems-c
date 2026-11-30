// Disk scheduling: in what order should the disk arm serve pending requests?
// Moving the arm (seeking) is the slowest part of a hard-disk access, so the
// goal is to travel as few cylinders as possible without starving anyone.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#define N 8
#define MAX_CYLINDER 199  // cylinders 0..199
#define MAX_PATH (N + 4)

static const int requests[N] = {98, 183, 37, 122, 14, 124, 65, 67};
static const int START = 53;

static int compareInts(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }

static int report(const char *name, const char *note, const int *path, int len) {
    int total = 0;
    printf("%s  %s\n  ", name, note);
    for (int i = 0; i < len; i++) {
        printf("%d%s", path[i], i + 1 < len ? " -> " : "");
        if (i > 0) total += abs(path[i] - path[i - 1]);
    }
    printf("\n  head movement: %d cylinders\n\n", total);
    return total;
}

int main(void) {
    int sorted[N];
    for (int i = 0; i < N; i++) sorted[i] = requests[i];
    qsort(sorted, N, sizeof sorted[0], compareInts);
    int split = 0;  // first request at or above the starting cylinder
    while (split < N && sorted[split] < START) split++;

    int path[MAX_PATH], len, totals[6];
    printf("Requests: 98 183 37 122 14 124 65 67, head starts at %d, disk has cylinders 0-%d\n\n", START, MAX_CYLINDER);

    // FCFS: serve in arrival order. Fair, but the arm zig-zags.
    len = 0;
    path[len++] = START;
    for (int i = 0; i < N; i++) path[len++] = requests[i];
    totals[0] = report("FCFS", "(first come, first served)", path, len);

    // SSTF: always go to the nearest request. Short seeks, but far requests can starve.
    len = 0;
    path[len++] = START;
    bool served[N] = {false};
    for (int step = 0, head = START; step < N; step++) {
        int best = -1;
        for (int i = 0; i < N; i++)
            if (!served[i] && (best == -1 || abs(requests[i] - head) < abs(requests[best] - head))) best = i;
        served[best] = true;
        head = requests[best];
        path[len++] = head;
    }
    totals[1] = report("SSTF", "(shortest seek time first)", path, len);

    // SCAN: sweep up to the last cylinder, then reverse (the elevator algorithm).
    len = 0;
    path[len++] = START;
    for (int i = split; i < N; i++) path[len++] = sorted[i];
    path[len++] = MAX_CYLINDER;
    for (int i = split - 1; i >= 0; i--) path[len++] = sorted[i];
    totals[2] = report("SCAN", "(elevator: sweep to the end, then reverse)", path, len);

    // C-SCAN: sweep up to the end, jump back to cylinder 0, sweep up again. More uniform waiting.
    len = 0;
    path[len++] = START;
    for (int i = split; i < N; i++) path[len++] = sorted[i];
    path[len++] = MAX_CYLINDER;
    path[len++] = 0;
    for (int i = 0; i < split; i++) path[len++] = sorted[i];
    totals[3] = report("C-SCAN", "(circular: return jump counted as movement)", path, len);

    // LOOK: like SCAN, but reverse at the last request instead of the disk edge.
    len = 0;
    path[len++] = START;
    for (int i = split; i < N; i++) path[len++] = sorted[i];
    for (int i = split - 1; i >= 0; i--) path[len++] = sorted[i];
    totals[4] = report("LOOK", "(SCAN that turns around at the last request)", path, len);

    // C-LOOK: like C-SCAN, but jump only as far as the lowest pending request.
    len = 0;
    path[len++] = START;
    for (int i = split; i < N; i++) path[len++] = sorted[i];
    for (int i = 0; i < split; i++) path[len++] = sorted[i];
    totals[5] = report("C-LOOK", "(C-SCAN that jumps only to the lowest request)", path, len);

    const char *names[] = {"FCFS", "SSTF", "SCAN", "C-SCAN", "LOOK", "C-LOOK"};
    printf("Summary (all sweeps start towards higher cylinders):\n");
    for (int i = 0; i < 6; i++) printf("  %-7s %4d cylinders\n", names[i], totals[i]);
    return 0;
}
