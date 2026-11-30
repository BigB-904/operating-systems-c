// Producer-consumer (bounded buffer), solved with two counting semaphores and
// a mutex:
//   empty - number of free slots   (producers wait on it when the buffer is full)
//   full  - number of filled slots (consumers wait on it when the buffer is empty)
//   mutex - protects the buffer and its indices
#define _GNU_SOURCE
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <unistd.h>

#define BUFFER_SIZE 4
#define PRODUCERS 2
#define CONSUMERS 2
#define ITEMS_PER_PRODUCER 6

static int buffer[BUFFER_SIZE];
static int in = 0, out = 0, itemsInBuffer = 0;
static sem_t empty, full;
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

static void *producer(void *arg) {
    int id = *(int *)arg;
    for (int i = 1; i <= ITEMS_PER_PRODUCER; i++) {
        int item = id * 100 + i;
        sem_wait(&empty);  // block while the buffer is full
        pthread_mutex_lock(&mutex);
        buffer[in] = item;
        in = (in + 1) % BUFFER_SIZE;  // circular buffer
        itemsInBuffer++;
        printf("  producer %d  put  %3d   buffer %d/%d\n", id, item, itemsInBuffer, BUFFER_SIZE);
        pthread_mutex_unlock(&mutex);
        sem_post(&full);  // wake a waiting consumer
        usleep(15000);
    }
    return NULL;
}

static void *consumer(void *arg) {
    int id = *(int *)arg;
    int share = PRODUCERS * ITEMS_PER_PRODUCER / CONSUMERS;
    for (int i = 0; i < share; i++) {
        sem_wait(&full);  // block while the buffer is empty
        pthread_mutex_lock(&mutex);
        int item = buffer[out];
        out = (out + 1) % BUFFER_SIZE;
        itemsInBuffer--;
        printf("  consumer %d  took %3d   buffer %d/%d\n", id, item, itemsInBuffer, BUFFER_SIZE);
        pthread_mutex_unlock(&mutex);
        sem_post(&empty);  // wake a waiting producer
        usleep(40000);     // consumers are slower, so the buffer fills up and producers must wait
    }
    return NULL;
}

int main(void) {
    sem_init(&empty, 0, BUFFER_SIZE);
    sem_init(&full, 0, 0);

    pthread_t threads[PRODUCERS + CONSUMERS];
    int ids[PRODUCERS + CONSUMERS];
    for (int i = 0; i < PRODUCERS; i++) {
        ids[i] = i + 1;
        pthread_create(&threads[i], NULL, producer, &ids[i]);
    }
    for (int i = 0; i < CONSUMERS; i++) {
        ids[PRODUCERS + i] = i + 1;
        pthread_create(&threads[PRODUCERS + i], NULL, consumer, &ids[PRODUCERS + i]);
    }
    for (int i = 0; i < PRODUCERS + CONSUMERS; i++) pthread_join(threads[i], NULL);

    printf("All %d items were produced and consumed; the buffer never overflowed or underflowed.\n",
           PRODUCERS * ITEMS_PER_PRODUCER);
    sem_destroy(&empty);
    sem_destroy(&full);
    return 0;
}
