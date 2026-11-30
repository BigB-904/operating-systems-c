// Zombie: a child that has exited but whose parent has not called wait() yet.
//         The kernel keeps its PID and exit status until the parent reaps it.
// Orphan: a child whose parent exited first. It is adopted by init (PID 1)
//         or by the nearest "subreaper" process, which reaps it later.
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

// Reads a process's one-letter state (R running, S sleeping, Z zombie) from /proc
static char processState(pid_t pid) {
    char path[64];
    snprintf(path, sizeof path, "/proc/%d/stat", pid);
    FILE *f = fopen(path, "r");
    if (!f) return '-';
    char state = '?';
    if (fscanf(f, "%*d (%*[^)]) %c", &state) != 1) state = '?';  // format: pid (name) state ...
    fclose(f);
    return state;
}

int main(void) {
    printf("=== Zombie ===\n");
    fflush(stdout);
    pid_t child = fork();
    if (child == 0) _exit(0);  // the child finishes immediately

    sleep(1);  // the parent is "busy" and has not called wait() yet
    printf("  child %d state: %c   (Z = zombie: finished, but not reaped)\n", child, processState(child));
    waitpid(child, NULL, 0);
    printf("  after waitpid(): %c   (- = removed from the process table)\n", processState(child));

    printf("\n=== Orphan ===\n");
    fflush(stdout);
    int fd[2];  // the orphan reports back through a pipe, since we can't wait() for it
    if (pipe(fd) == -1) {
        perror("pipe");
        return 1;
    }

    pid_t middle = fork();
    if (middle == 0) {
        if (fork() == 0) {
            // grandchild
            close(fd[0]);
            pid_t before = getppid();
            sleep(1);  // meanwhile, its parent exits
            pid_t after = getppid();
            char msg[160];
            int n = snprintf(msg, sizeof msg, "  orphan %d: parent was %d, now adopted by %d\n", getpid(), before, after);
            if (write(fd[1], msg, (size_t)n) != n) _exit(1);
            _exit(0);
        }
        usleep(200000);
        _exit(0);  // the middle process exits, orphaning the grandchild
    }

    close(fd[1]);
    waitpid(middle, NULL, 0);
    printf("  middle process %d has exited\n", middle);
    char buf[256];
    ssize_t n;
    while ((n = read(fd[0], buf, sizeof buf - 1)) > 0) {
        buf[n] = '\0';
        fputs(buf, stdout);
    }
    close(fd[0]);
    printf("  (PID 1 is init; on desktops and WSL a session \"subreaper\" may adopt it instead)\n");
    return 0;
}
