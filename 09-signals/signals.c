// Signals are software interrupts delivered to a process: by the kernel
// (SIGCHLD, SIGALRM, SIGSEGV), by the terminal (Ctrl+C sends SIGINT) or by
// another process through kill(). A handler lets the process react instead
// of being terminated.
#define _GNU_SOURCE
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

// A handler may only touch volatile sig_atomic_t variables and call
// async-signal-safe functions, so it simply records what happened.
static volatile sig_atomic_t interrupts = 0;
static volatile sig_atomic_t usr1Count = 0;
static volatile sig_atomic_t alarmFired = 0;
static volatile sig_atomic_t childExited = 0;

static void handler(int sig) {
    switch (sig) {
        case SIGINT:  interrupts++; break;
        case SIGUSR1: usr1Count++; break;
        case SIGALRM: alarmFired = 1; break;
        case SIGCHLD: childExited = 1; break;
        default: break;
    }
}

static void install(int sig) {
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;  // restart slow system calls instead of failing with EINTR
    if (sigaction(sig, &sa, NULL) == -1) {
        perror("sigaction");
        exit(1);
    }
}

int main(void) {
    install(SIGINT);
    install(SIGUSR1);
    install(SIGALRM);
    install(SIGCHLD);

    printf("1. raise(SIGINT): the same signal Ctrl+C sends, but handled\n");
    raise(SIGINT);
    printf("   handler ran %d time(s) and the program keeps going\n\n", (int)interrupts);

    // Block the signals we are about to wait for, then wait with sigsuspend(),
    // which unblocks and sleeps atomically, so a signal can't slip in between.
    sigset_t block, old;
    sigemptyset(&block);
    sigaddset(&block, SIGCHLD);
    sigaddset(&block, SIGALRM);
    sigprocmask(SIG_BLOCK, &block, &old);

    printf("2. A child sends SIGUSR1 to its parent three times, then exits (SIGCHLD)\n");
    fflush(stdout);
    pid_t parent = getpid();
    pid_t child = fork();
    if (child == 0) {
        for (int i = 0; i < 3; i++) {
            kill(parent, SIGUSR1);
            usleep(100000);  // ordinary signals don't queue: two pending SIGUSR1s merge into one
        }
        _exit(0);
    }
    while (!childExited) sigsuspend(&old);
    waitpid(child, NULL, 0);
    printf("   received SIGUSR1 %d times, then SIGCHLD when the child exited\n\n", (int)usr1Count);

    printf("3. alarm(1) asks the kernel for SIGALRM in one second (the basis of timeouts)\n");
    alarm(1);
    while (!alarmFired) sigsuspend(&old);
    printf("   SIGALRM arrived\n\n");
    sigprocmask(SIG_SETMASK, &old, NULL);

    printf("4. Ignoring a signal\n");
    signal(SIGUSR2, SIG_IGN);
    raise(SIGUSR2);
    printf("   SIGUSR2 was ignored; by default it would have terminated the process\n\n");

    printf("5. A signal with no handler uses its default action\n");
    fflush(stdout);
    child = fork();
    if (child == 0) {
        signal(SIGTERM, SIG_DFL);
        pause();  // wait forever
        _exit(0);
    }
    usleep(100000);
    kill(child, SIGTERM);
    int status;
    waitpid(child, &status, 0);
    if (WIFSIGNALED(status))
        printf("   child %d ended by signal %d (%s), the default action for SIGTERM\n", child, WTERMSIG(status),
               strsignal(WTERMSIG(status)));
    return 0;
}
