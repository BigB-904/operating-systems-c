// fork() creates a new process by duplicating the calling one.
// It returns 0 in the child, the child's PID in the parent, and -1 on error.
// After the fork, parent and child have SEPARATE copies of all memory.
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    int value = 100;

    printf("Parent process: PID %d\n", getpid());
    fflush(stdout);  // flush first, or text still in the buffer gets printed by both processes

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return EXIT_FAILURE;
    }

    if (pid == 0) {
        // ---------- child ----------
        value += 50;  // changes only the child's copy
        printf("  Child:  PID %d, parent PID %d, value = %d\n", getpid(), getppid(), value);
        exit(7);      // the parent can read this exit status
    }

    // ---------- parent ----------
    int status;
    waitpid(pid, &status, 0);  // wait for the child (and reap it, so it doesn't stay a zombie)
    printf("  Parent: child %d exited with status %d; parent's value is still %d\n", pid, WEXITSTATUS(status),
           value);

    // n forks in a row create 2^n processes: every existing process forks again
    printf("\nThree forks in a row:\n");
    fflush(stdout);
    pid_t root = getpid();
    fork();
    fork();
    fork();
    printf("  hello from PID %d (parent %d)\n", getpid(), getppid());
    fflush(stdout);

    while (wait(NULL) > 0) {
        // each process waits for all of its own children before exiting
    }
    if (getpid() == root) printf("8 processes said hello (2^3)\n");
    return EXIT_SUCCESS;
}
