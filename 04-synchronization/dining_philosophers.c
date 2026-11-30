// Dining philosophers: five philosophers share five forks, and each needs both
// neighbouring forks to eat. If everyone picks up their left fork first, they
// can all wait forever for the right one: a deadlock caused by circular wait.
// Fix used here: resource ordering. Every philosopher picks up the
// LOWER-numbered fork first, so a cycle of waiting can never form.
#define _GNU_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <unistd.h>

#define N 5
#define MEALS 3

static pthread_mutex_t forks[N];
static pthread_mutex_t printLock = PTHREAD_MUTEX_INITIALIZER;
static const char *names[N] = {"Aristotle", "Kant", "Plato", "Socrates", "Confucius"};

static void say(int id, const char *action, int meal) {
    pthread_mutex_lock(&printLock);
    if (meal > 0) printf("  %-10s %s (meal %d/%d)\n", names[id], action, meal, MEALS);
    else printf("  %-10s %s\n", names[id], action);
    pthread_mutex_unlock(&printLock);
}

static void *philosopher(void *arg) {
    int id = *(int *)arg;
    int left = id, right = (id + 1) % N;
    int first = left < right ? left : right;  // always lock the lower-numbered fork first
    int second = left < right ? right : left;

    for (int meal = 1; meal <= MEALS; meal++) {
        say(id, "is thinking", 0);
        usleep(10000u * (unsigned)(id + 1));

        pthread_mutex_lock(&forks[first]);
        pthread_mutex_lock(&forks[second]);
        say(id, "is eating", meal);
        usleep(20000);
        pthread_mutex_unlock(&forks[second]);
        pthread_mutex_unlock(&forks[first]);
    }
    say(id, "is full and leaves the table", 0);
    return NULL;
}

int main(void) {
    pthread_t threads[N];
    int ids[N];
    for (int i = 0; i < N; i++) pthread_mutex_init(&forks[i], NULL);
    for (int i = 0; i < N; i++) {
        ids[i] = i;
        pthread_create(&threads[i], NULL, philosopher, &ids[i]);
    }
    for (int i = 0; i < N; i++) pthread_join(threads[i], NULL);
    for (int i = 0; i < N; i++) pthread_mutex_destroy(&forks[i]);
    printf("Everyone ate %d meals. No deadlock.\n", MEALS);
    return 0;
}
