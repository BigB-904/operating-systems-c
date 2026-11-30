// Race condition: threads update shared data at the same time and the result
// depends on timing. counter++ is really three steps (load, add, store), so two
// threads can load the same old value and one update is lost.
// Fixes: a mutex around the critical section, or an atomic operation.
#define _GNU_SOURCE
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>

#define THREADS 4
#define INCREMENTS 1000000

// volatile only stops the compiler from collapsing the loop; it does NOT make ++ thread-safe
static volatile long unsafeCounter = 0;
static long mutexCounter = 0;
static atomic_long atomicCounter = 0;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

static void *unsafeIncrement(void *arg) {
    (void)arg;
    for (int i = 0; i < INCREMENTS; i++) unsafeCounter++;
    return NULL;
}

static void *mutexIncrement(void *arg) {
    (void)arg;
    for (int i = 0; i < INCREMENTS; i++) {
        pthread_mutex_lock(&lock);  // enter the critical section: one thread at a time
        mutexCounter++;
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

static void *atomicIncrement(void *arg) {
    (void)arg;
    for (int i = 0; i < INCREMENTS; i++) atomic_fetch_add(&atomicCounter, 1);  // one indivisible CPU instruction
    return NULL;
}

static void run(void *(*fn)(void *)) {
    pthread_t t[THREADS];
    for (int i = 0; i < THREADS; i++) pthread_create(&t[i], NULL, fn, NULL);
    for (int i = 0; i < THREADS; i++) pthread_join(t[i], NULL);
}

int main(void) {
    const long expected = (long)THREADS * INCREMENTS;
    printf("%d threads each add 1 to a shared counter %d times (expected %ld)\n\n", THREADS, INCREMENTS, expected);

    run(unsafeIncrement);
    printf("  no protection : %8ld  -> %ld updates lost\n", unsafeCounter, expected - unsafeCounter);

    run(mutexIncrement);
    printf("  mutex         : %8ld  -> %s\n", mutexCounter, mutexCounter == expected ? "correct" : "WRONG");

    run(atomicIncrement);
    long a = atomic_load(&atomicCounter);
    printf("  atomic        : %8ld  -> %s\n", a, a == expected ? "correct" : "WRONG");

    printf("\nRun it again: the unprotected result changes every time, which is what makes races hard to debug.\n");
    return 0;
}
