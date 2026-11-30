// Contiguous memory allocation: placing processes into free blocks (holes).
//   First fit - take the first hole that is big enough (fastest search)
//   Best fit  - take the smallest hole that is big enough (smallest leftover)
//   Worst fit - take the largest hole (leftover stays big enough to reuse)
// The scattered leftovers that are too small to use are external fragmentation.
#include <stdio.h>

#define BLOCKS 5
#define PROCESSES 4

typedef enum { FIRST_FIT, BEST_FIT, WORST_FIT } Strategy;

static const int initialHoles[BLOCKS] = {100, 500, 200, 300, 600};  // KB
static const int requests[PROCESSES] = {212, 417, 112, 426};         // KB

static void allocate(Strategy strategy, const char *title) {
    int holes[BLOCKS];
    for (int b = 0; b < BLOCKS; b++) holes[b] = initialHoles[b];

    printf("\n=== %s ===\n", title);
    printf("  Process  Size   Placed in   Hole left\n");
    for (int p = 0; p < PROCESSES; p++) {
        int chosen = -1;
        for (int b = 0; b < BLOCKS; b++) {
            if (holes[b] < requests[p]) continue;
            if (chosen == -1) {
                chosen = b;
                if (strategy == FIRST_FIT) break;
            } else if (strategy == BEST_FIT && holes[b] < holes[chosen]) {
                chosen = b;
            } else if (strategy == WORST_FIT && holes[b] > holes[chosen]) {
                chosen = b;
            }
        }

        if (chosen == -1) {
            printf("  P%-7d %-6d must wait (no hole is large enough)\n", p + 1, requests[p]);
        } else {
            holes[chosen] -= requests[p];  // the rest of the block stays free
            printf("  P%-7d %-6d Block %-5d %d KB\n", p + 1, requests[p], chosen + 1, holes[chosen]);
        }
    }

    int totalFree = 0;
    printf("  Holes now: ");
    for (int b = 0; b < BLOCKS; b++) {
        printf("%d ", holes[b]);
        totalFree += holes[b];
    }
    printf("(total free %d KB)\n", totalFree);
}

int main(void) {
    printf("Free blocks (KB): ");
    for (int b = 0; b < BLOCKS; b++) printf("B%d=%d ", b + 1, initialHoles[b]);
    printf("\nProcess sizes (KB): ");
    for (int p = 0; p < PROCESSES; p++) printf("P%d=%d ", p + 1, requests[p]);
    printf("\n");

    allocate(FIRST_FIT, "First Fit");
    allocate(BEST_FIT, "Best Fit");
    allocate(WORST_FIT, "Worst Fit");

    printf("\nHere best fit placed every process. In first and worst fit, P4 (426 KB) has to wait even\n"
           "though enough memory is free in total, because no single hole is big enough:\n"
           "external fragmentation. Compaction or paging solves this.\n");
    return 0;
}
