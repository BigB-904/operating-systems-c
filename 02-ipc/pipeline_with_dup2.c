// Recreates the shell pipeline
//     ls -1 /etc | grep conf | head -n 5
// with pipe(), fork(), dup2() and execvp(). This is what a shell does when you
// type '|': connect one program's stdout to the next program's stdin.
#define _GNU_SOURCE
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    char *ls[] = {"ls", "-1", "/etc", NULL};
    char *grep[] = {"grep", "conf", NULL};
    char *head[] = {"head", "-n", "5", NULL};
    char **commands[] = {ls, grep, head};
    enum { COUNT = 3 };

    printf("$ ls -1 /etc | grep conf | head -n 5\n");
    fflush(stdout);

    int prevRead = -1;  // read end of the previous pipe = stdin of the next command
    pid_t pids[COUNT];

    for (int i = 0; i < COUNT; i++) {
        int fd[2] = {-1, -1};
        bool last = (i == COUNT - 1);
        if (!last && pipe(fd) == -1) {
            perror("pipe");
            return 1;
        }

        pids[i] = fork();
        if (pids[i] < 0) {
            perror("fork");
            return 1;
        }
        if (pids[i] == 0) {
            if (prevRead != -1) {  // stdin comes from the previous command
                dup2(prevRead, STDIN_FILENO);
                close(prevRead);
            }
            if (!last) {  // stdout goes into the next pipe
                close(fd[0]);
                dup2(fd[1], STDOUT_FILENO);
                close(fd[1]);
            }
            execvp(commands[i][0], commands[i]);
            perror("execvp");
            _exit(127);
        }

        // Parent: close every end it no longer needs, or readers never see end-of-file
        if (prevRead != -1) close(prevRead);
        if (!last) {
            close(fd[1]);
            prevRead = fd[0];
        }
    }

    for (int i = 0; i < COUNT; i++) {
        int status;
        waitpid(pids[i], &status, 0);
        if (WIFEXITED(status))
            printf("[%s exited with code %d]\n", commands[i][0], WEXITSTATUS(status));
        else if (WIFSIGNALED(status))
            printf("[%s stopped by %s: its reader closed early]\n", commands[i][0], strsignal(WTERMSIG(status)));
    }
    return 0;
}
