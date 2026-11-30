// Threads are independent flows of execution inside ONE process.
// They share the heap and globals, but each thread has its own stack.
// Part 1 shows creating, passing arguments to and joining threads.
// Part 2 splits a big sum across threads and compares it with one thread.
#define _GNU_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define N 20000000L
#define THREADS 4

static int *numbers;  // shared by all threads; read-only, so no lock is needed

struct Task {
    int id;
    long start, end;  // half-open range [start, end)
    long long sum;    // the thread's result
};

static double now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static void *greet(void *arg) {
    int id = *(int *)arg;
    int local = id * 100;  // lives on this thread's own stack
    printf("  hello from thread %d (its local variable = %d)\n", id, local);
    int *result = malloc(sizeof *result);  // heap memory survives after the thread ends
    if (result) *result = id * id;
    return result;
}

static void *partialSum(void *arg) {
    struct Task *task = arg;
    long long sum = 0;
    for (long i = task->start; i < task->end; i++) sum += numbers[i];
    task->sum = sum;
    return NULL;
}

int main(void) {
    printf("1. Creating threads and collecting their return values\n");
    pthread_t t[3];
    int ids[3] = {1, 2, 3};
    for (int i = 0; i < 3; i++) pthread_create(&t[i], NULL, greet, &ids[i]);
    for (int i = 0; i < 3; i++) {
        void *ret = NULL;
        pthread_join(t[i], &ret);  // wait for the thread and receive what it returned
        if (ret) {
            printf("  thread %d returned %d\n", ids[i], *(int *)ret);
            free(ret);
        }
    }

    printf("\n2. Summing %ld numbers\n", N);
    numbers = malloc((size_t)N * sizeof *numbers);
    if (!numbers) {
        perror("malloc");
        return 1;
    }
    for (long i = 0; i < N; i++) numbers[i] = (int)(i % 1000);

    double start = now();
    struct Task whole = {0, 0, N, 0};
    partialSum(&whole);
    double serial = now() - start;
    printf("  1 thread : sum = %lld in %.3f s\n", whole.sum, serial);

    pthread_t workers[THREADS];
    struct Task tasks[THREADS];
    long chunk = N / THREADS;
    start = now();
    for (int i = 0; i < THREADS; i++) {
        tasks[i] = (struct Task){i, i * chunk, (i == THREADS - 1) ? N : (i + 1) * chunk, 0};
        pthread_create(&workers[i], NULL, partialSum, &tasks[i]);
    }
    long long total = 0;
    for (int i = 0; i < THREADS; i++) {
        pthread_join(workers[i], NULL);
        total += tasks[i].sum;
    }
    double parallel = now() - start;
    printf("  %d threads: sum = %lld in %.3f s  (%s, %.1fx speed-up)\n", THREADS, total, parallel,
           total == whole.sum ? "same result" : "MISMATCH", serial / parallel);
    printf("  (speed-up depends on how many CPU cores are free)\n");

    free(numbers);
    return 0;
}
