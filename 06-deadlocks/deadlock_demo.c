// A real deadlock between two threads, then two ways to handle it.
// Thread A locks X then Y; thread B locks Y then X. Once each holds its first
// lock, both wait forever. All four Coffman conditions hold:
//   mutual exclusion, hold and wait, no preemption, circular wait.
// 1. Detection and recovery: wait with a timeout, then release and back off.
// 2. Prevention: everyone takes the locks in the same global order, so a
//    circular wait cannot form.
#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

static pthread_mutex_t lockX = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t lockY = PTHREAD_MUTEX_INITIALIZER;
static pthread_barrier_t bothHoldFirstLock;

typedef struct {
    const char *name;
    pthread_mutex_t *first, *second;
    const char *firstName, *secondName;
} Worker;

static void *timedWorker(void *arg) {
    Worker *w = arg;
    pthread_mutex_lock(w->first);
    printf("  %s holds %s, wants %s\n", w->name, w->firstName, w->secondName);
    pthread_barrier_wait(&bothHoldFirstLock);  // guarantee the deadlock actually happens

    struct timespec deadline;
    clock_gettime(CLOCK_REALTIME, &deadline);
    deadline.tv_sec += 1;
    int rc = pthread_mutex_timedlock(w->second, &deadline);
    if (rc == ETIMEDOUT) {
        printf("  %s waited 1 s for %s: deadlock detected, releasing %s\n", w->name, w->secondName, w->firstName);
    } else {
        printf("  %s got %s\n", w->name, w->secondName);
        pthread_mutex_unlock(w->second);
    }
    pthread_mutex_unlock(w->first);
    return NULL;
}

static void *orderedWorker(void *arg) {
    Worker *w = arg;
    pthread_mutex_lock(&lockX);  // everyone takes X before Y
    pthread_mutex_lock(&lockY);
    printf("  %s holds X and Y, does its work\n", w->name);
    usleep(50000);
    pthread_mutex_unlock(&lockY);
    pthread_mutex_unlock(&lockX);
    printf("  %s released both locks\n", w->name);
    return NULL;
}

static void runPair(void *(*fn)(void *), Worker *a, Worker *b) {
    pthread_t ta, tb;
    pthread_create(&ta, NULL, fn, a);
    pthread_create(&tb, NULL, fn, b);
    pthread_join(ta, NULL);
    pthread_join(tb, NULL);
}

int main(void) {
    Worker a = {"Thread A", &lockX, &lockY, "X", "Y"};
    Worker b = {"Thread B", &lockY, &lockX, "Y", "X"};

    printf("1. Opposite lock order -> deadlock, recovered with a timeout\n");
    pthread_barrier_init(&bothHoldFirstLock, NULL, 2);
    runPair(timedWorker, &a, &b);
    pthread_barrier_destroy(&bothHoldFirstLock);

    printf("\n2. Same lock order for everyone -> deadlock is impossible\n");
    runPair(orderedWorker, &a, &b);
    return 0;
}
