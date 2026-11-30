// POSIX shared memory: two processes map the same physical pages, so data one
// writes is immediately visible to the other. It is the fastest form of IPC,
// but it gives no synchronisation, so a process-shared semaphore placed inside
// the region tells the reader when the data is ready.
#define _GNU_SOURCE
#include <fcntl.h>
#include <semaphore.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#define SHM_NAME "/os_concepts_demo"
#define COUNT 10

struct SharedData {
    sem_t ready;  // posted by the writer once the data is complete
    int squares[COUNT];
    char message[64];
};

int main(void) {
    int fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0600);  // appears as /dev/shm/os_concepts_demo
    if (fd == -1) {
        perror("shm_open");
        return 1;
    }
    if (ftruncate(fd, sizeof(struct SharedData)) == -1) {
        perror("ftruncate");
        return 1;
    }

    struct SharedData *shared = mmap(NULL, sizeof *shared, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (shared == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    close(fd);  // the mapping stays valid without the descriptor

    sem_init(&shared->ready, 1, 0);  // pshared = 1: usable across processes; starts at 0

    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }
    if (pid == 0) {
        // Child (writer): no copying, it writes straight into the shared pages
        for (int i = 0; i < COUNT; i++) shared->squares[i] = (i + 1) * (i + 1);
        snprintf(shared->message, sizeof shared->message, "written by child PID %d", getpid());
        sem_post(&shared->ready);
        _exit(0);
    }

    // Parent (reader): blocks until the child says the data is ready
    sem_wait(&shared->ready);
    printf("Parent (PID %d) reads shared memory, %s:\n  ", getpid(), shared->message);
    for (int i = 0; i < COUNT; i++) printf("%d ", shared->squares[i]);
    printf("\n");

    waitpid(pid, NULL, 0);
    sem_destroy(&shared->ready);
    munmap(shared, sizeof *shared);
    shm_unlink(SHM_NAME);  // remove the object; otherwise it lives until reboot
    printf("Shared memory unmapped and unlinked.\n");
    return 0;
}
