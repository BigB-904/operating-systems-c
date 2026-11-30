// The exec family replaces the current process image with a new program.
// fork() + exec() + wait() is exactly how a shell runs every command.
// The wait status tells the parent HOW the child ended: a normal exit with a
// code, or termination by a signal.
#define _GNU_SOURCE
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static void report(pid_t pid, int status) {
    if (WIFEXITED(status))
        printf("  -> child %d exited normally with code %d\n", pid, WEXITSTATUS(status));
    else if (WIFSIGNALED(status))
        printf("  -> child %d was killed by signal %d (%s)\n", pid, WTERMSIG(status), strsignal(WTERMSIG(status)));
}

static pid_t run(char *const argv[]) {
    fflush(stdout);
    pid_t pid = fork();
    if (pid == 0) {
        execvp(argv[0], argv);  // only returns if it failed
        fprintf(stderr, "  execvp(\"%s\") failed\n", argv[0]);
        _exit(127);             // the code shells use for "command not found"
    }
    return pid;
}

int main(void) {
    int status;
    pid_t pid;

    printf("1. Run `echo` in a child process\n");
    char *echoArgs[] = {"echo", "  Hello from a brand-new program image!", NULL};
    pid = run(echoArgs);
    waitpid(pid, &status, 0);
    report(pid, status);

    printf("\n2. A program that fails with exit code 3\n");
    char *failArgs[] = {"sh", "-c", "exit 3", NULL};
    pid = run(failArgs);
    waitpid(pid, &status, 0);
    report(pid, status);

    printf("\n3. A program that does not exist\n");
    char *missingArgs[] = {"no-such-program", NULL};
    pid = run(missingArgs);
    waitpid(pid, &status, 0);
    report(pid, status);

    printf("\n4. Terminating a child with a signal\n");
    char *sleepArgs[] = {"sleep", "30", NULL};
    pid = run(sleepArgs);
    printf("  started `sleep 30` as PID %d, sending SIGTERM\n", pid);
    kill(pid, SIGTERM);
    waitpid(pid, &status, 0);
    report(pid, status);

    printf("\n5. Three children, reaped in the order they finish\n");
    fflush(stdout);
    for (int i = 0; i < 3; i++) {
        if (fork() == 0) {
            usleep((useconds_t)(3 - i) * 100000);  // child 0 sleeps the longest
            _exit(10 + i);
        }
    }
    while ((pid = wait(&status)) > 0) report(pid, status);
    return 0;
}
