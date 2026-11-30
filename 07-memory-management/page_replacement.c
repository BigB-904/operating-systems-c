// Page replacement: when every frame is full and a new page is needed,
// which page should be evicted?
//   FIFO    - the page that has been in memory the longest
//   LRU     - the page that has gone unused for the longest time
//   Optimal - the page that will not be needed for the longest time. It needs
//             to know the future, so it is only a benchmark for the others.
#include <stdbool.h>
#include <stdio.h>

#define MAX_FRAMES 8

typedef enum { FIFO, LRU, OPTIMAL } Algorithm;
static const char *algorithmNames[] = {"FIFO", "LRU", "Optimal"};

static int chooseVictim(Algorithm alg, const int *frames, const int *loadedAt, const int *lastUsed, int frameCount,
                        const int *refs, int n, int now) {
    int victim = 0;
    if (alg == FIFO) {
        for (int i = 1; i < frameCount; i++)
            if (loadedAt[i] < loadedAt[victim]) victim = i;
    } else if (alg == LRU) {
        for (int i = 1; i < frameCount; i++)
            if (lastUsed[i] < lastUsed[victim]) victim = i;
    } else {
        int farthest = -1;
        for (int i = 0; i < frameCount; i++) {
            int next = n;  // n means "never used again"
            for (int t = now + 1; t < n; t++) {
                if (refs[t] == frames[i]) {
                    next = t;
                    break;
                }
            }
            if (next > farthest) {
                farthest = next;
                victim = i;
            }
        }
    }
    return victim;
}

static int simulate(Algorithm alg, const int *refs, int n, int frameCount, bool verbose) {
    int frames[MAX_FRAMES], loadedAt[MAX_FRAMES], lastUsed[MAX_FRAMES];
    int used = 0, faults = 0;

    if (verbose) printf("\n%s, %d frames\n  Ref   Frames     Result\n", algorithmNames[alg], frameCount);
    for (int t = 0; t < n; t++) {
        int page = refs[t], slot = -1;
        for (int i = 0; i < used; i++)
            if (frames[i] == page) slot = i;

        bool hit = (slot != -1);
        if (!hit) {
            faults++;
            slot = (used < frameCount) ? used++ : chooseVictim(alg, frames, loadedAt, lastUsed, frameCount, refs, n, t);
            frames[slot] = page;
            loadedAt[slot] = t;
        }
        lastUsed[slot] = t;

        if (verbose) {
            printf("  %3d   ", page);
            for (int i = 0; i < frameCount; i++) {
                if (i < used) printf("%d ", frames[i]);
                else printf("- ");
            }
            printf("%*s%s\n", 11 - 2 * frameCount, "", hit ? "hit" : "FAULT");
        }
    }
    if (verbose) printf("  => %d page faults out of %d references\n", faults, n);
    return faults;
}

int main(void) {
    const int refs[] = {7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2, 1, 2, 0, 1, 7, 0, 1};
    const int n = (int)(sizeof refs / sizeof refs[0]);

    printf("Reference string: ");
    for (int i = 0; i < n; i++) printf("%d ", refs[i]);
    printf("\n");

    for (int alg = FIFO; alg <= OPTIMAL; alg++) simulate((Algorithm)alg, refs, n, 3, true);

    printf("\nPage faults as memory grows:\n  Frames   FIFO   LRU   Optimal\n");
    for (int f = 1; f <= 6; f++) {
        printf("  %6d %6d %5d %9d\n", f, simulate(FIFO, refs, n, f, false), simulate(LRU, refs, n, f, false),
               simulate(OPTIMAL, refs, n, f, false));
    }

    // Belady's anomaly: with FIFO, MORE frames can cause MORE faults
    const int belady[] = {1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5};
    const int bn = (int)(sizeof belady / sizeof belady[0]);
    printf("\nBelady's anomaly (FIFO on 1 2 3 4 1 2 5 1 2 3 4 5):\n");
    printf("  3 frames -> %d faults\n", simulate(FIFO, belady, bn, 3, false));
    printf("  4 frames -> %d faults  (more memory, more faults)\n", simulate(FIFO, belady, bn, 4, false));
    printf("  LRU and Optimal are stack algorithms and never show this anomaly.\n");
    return 0;
}
