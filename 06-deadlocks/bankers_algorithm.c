// Banker's algorithm (deadlock avoidance, Dijkstra).
// Every process declares the maximum resources it may ever need. A request is
// granted only if the system stays in a SAFE state: one where there is still
// some order (a safe sequence) in which every process can finish.
#include <stdbool.h>
#include <stdio.h>

#define P 5  // processes P0..P4
#define R 3  // resource types A, B, C

static int available[R] = {3, 3, 2};
static int maximum[P][R] = {{7, 5, 3}, {3, 2, 2}, {9, 0, 2}, {2, 2, 2}, {4, 3, 3}};
static int allocation[P][R] = {{0, 1, 0}, {2, 0, 0}, {3, 0, 2}, {2, 1, 1}, {0, 0, 2}};
static int need[P][R];  // need = maximum - allocation

static void printState(void) {
    printf("  Process  Allocation Max        Need\n");
    printf("           A  B  C    A  B  C    A  B  C\n");
    for (int i = 0; i < P; i++) {
        printf("  P%d       ", i);
        for (int j = 0; j < R; j++) printf("%-3d", allocation[i][j]);
        printf("  ");
        for (int j = 0; j < R; j++) printf("%-3d", maximum[i][j]);
        printf("  ");
        for (int j = 0; j < R; j++) printf("%-3d", need[i][j]);
        printf("\n");
    }
    printf("  Available: A=%d B=%d C=%d\n", available[0], available[1], available[2]);
}

static void printSequence(const int seq[P]) {
    for (int i = 0; i < P; i++) printf("P%d%s", seq[i], i + 1 < P ? " -> " : "\n");
}

// Safety algorithm: repeatedly find a process whose remaining need fits in
// `work`, let it finish, and reclaim everything it holds.
static bool isSafe(int sequence[P]) {
    int work[R];
    bool finished[P] = {false};
    for (int j = 0; j < R; j++) work[j] = available[j];

    for (int count = 0; count < P;) {
        bool progress = false;
        for (int i = 0; i < P; i++) {
            if (finished[i]) continue;
            bool fits = true;
            for (int j = 0; j < R; j++)
                if (need[i][j] > work[j]) fits = false;
            if (fits) {
                for (int j = 0; j < R; j++) work[j] += allocation[i][j];
                finished[i] = true;
                sequence[count++] = i;
                progress = true;
            }
        }
        if (!progress) return false;  // nobody can finish with what is left: unsafe
    }
    return true;
}

// Resource-request algorithm
static void request(int p, const int req[R]) {
    printf("\nP%d requests (A=%d, B=%d, C=%d): ", p, req[0], req[1], req[2]);
    for (int j = 0; j < R; j++) {
        if (req[j] > need[p][j]) {
            printf("ERROR - more than its declared maximum\n");
            return;
        }
    }
    for (int j = 0; j < R; j++) {
        if (req[j] > available[j]) {
            printf("WAIT - not enough resources free right now\n");
            return;
        }
    }

    // Pretend to grant it...
    for (int j = 0; j < R; j++) {
        available[j] -= req[j];
        allocation[p][j] += req[j];
        need[p][j] -= req[j];
    }
    int seq[P];
    if (isSafe(seq)) {
        printf("GRANTED - still safe, sequence ");
        printSequence(seq);
        return;
    }
    // ...and roll back if the new state would be unsafe
    for (int j = 0; j < R; j++) {
        available[j] += req[j];
        allocation[p][j] -= req[j];
        need[p][j] += req[j];
    }
    printf("DENIED - granting it would leave the system in an unsafe state\n");
}

int main(void) {
    for (int i = 0; i < P; i++)
        for (int j = 0; j < R; j++) need[i][j] = maximum[i][j] - allocation[i][j];

    printf("Initial state:\n");
    printState();

    int seq[P];
    if (isSafe(seq)) {
        printf("\nThe system is SAFE. Safe sequence: ");
        printSequence(seq);
    } else {
        printf("\nThe system is UNSAFE.\n");
    }

    request(1, (const int[R]){1, 0, 2});  // fits and keeps the system safe
    request(4, (const int[R]){3, 3, 0});  // more than is available
    request(0, (const int[R]){0, 2, 0});  // available, but would make the system unsafe

    printf("\nFinal state:\n");
    printState();
    return 0;
}
