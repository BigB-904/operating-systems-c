// Readers-writers problem: any number of readers may read at the same time,
// but a writer needs the data to itself. This is the classic "first"
// readers-writers solution: the first reader in locks writers out, and the
// last reader out lets them back in.
// Trade-off: a steady stream of readers can starve the writers.
#define _GNU_SOURCE
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <unistd.h>

#define READERS 4
#define WRITERS 2

static int sharedData = 0;
static int activeReaders = 0;
static sem_t resource;                                       // held by a writer, or by the group of readers
static pthread_mutex_t countLock = PTHREAD_MUTEX_INITIALIZER;  // protects activeReaders

static void *reader(void *arg) {
    int id = *(int *)arg;
    for (int round = 0; round < 3; round++) {
        pthread_mutex_lock(&countLock);
        if (++activeReaders == 1) sem_wait(&resource);  // first reader locks out writers
        int inside = activeReaders;
        pthread_mutex_unlock(&countLock);

        printf("  reader %d reads %3d   (%d reader(s) inside)\n", id, sharedData, inside);
        usleep(30000);

        pthread_mutex_lock(&countLock);
        if (--activeReaders == 0) sem_post(&resource);  // last reader lets writers in
        pthread_mutex_unlock(&countLock);
        usleep(20000u * (unsigned)id);
    }
    return NULL;
}

static void *writer(void *arg) {
    int id = *(int *)arg;
    for (int round = 0; round < 3; round++) {
        usleep(25000);
        sem_wait(&resource);  // exclusive access
        sharedData += 10;
        printf("  WRITER %d writes %3d  (alone)\n", id, sharedData);
        usleep(30000);
        sem_post(&resource);
    }
    return NULL;
}

int main(void) {
    sem_init(&resource, 0, 1);
    pthread_t threads[READERS + WRITERS];
    int ids[READERS + WRITERS];

    for (int i = 0; i < READERS; i++) {
        ids[i] = i + 1;
        pthread_create(&threads[i], NULL, reader, &ids[i]);
    }
    for (int i = 0; i < WRITERS; i++) {
        ids[READERS + i] = i + 1;
        pthread_create(&threads[READERS + i], NULL, writer, &ids[READERS + i]);
    }
    for (int i = 0; i < READERS + WRITERS; i++) pthread_join(threads[i], NULL);

    printf("Final value: %d (every write happened alone; reads overlapped)\n", sharedData);
    sem_destroy(&resource);
    return 0;
}
