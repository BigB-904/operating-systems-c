// A pipe is a one-way byte channel between related processes:
// fd[0] is the read end, fd[1] is the write end.
// Two pipes give two-way communication: the parent sends text to the child,
// the child sends it back in upper case.
#define _GNU_SOURCE
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    int toChild[2], toParent[2];
    if (pipe(toChild) == -1 || pipe(toParent) == -1) {
        perror("pipe");
        return 1;
    }

    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        // Child: close the ends it does not use
        close(toChild[1]);
        close(toParent[0]);
        char buf[256];
        ssize_t n;
        while ((n = read(toChild[0], buf, sizeof buf)) > 0) {  // read() returns 0 once the writer closes
            for (ssize_t i = 0; i < n; i++) buf[i] = (char)toupper((unsigned char)buf[i]);
            if (write(toParent[1], buf, (size_t)n) != n) _exit(1);
        }
        close(toChild[0]);
        close(toParent[1]);
        _exit(0);
    }

    // Parent
    close(toChild[0]);
    close(toParent[1]);

    const char *messages[] = {
        "hello from the parent process\n",
        "a pipe carries a stream of raw bytes\n",
        "the reader sees end-of-file when every writer closes\n",
    };
    for (int i = 0; i < 3; i++) {
        size_t len = strlen(messages[i]);
        if (write(toChild[1], messages[i], len) != (ssize_t)len) {
            perror("write");
            return 1;
        }
        printf("  sent:     %s", messages[i]);
    }
    close(toChild[1]);  // signals end-of-file to the child

    char reply[512];
    size_t total = 0;
    ssize_t n;
    while (total < sizeof reply - 1 && (n = read(toParent[0], reply + total, sizeof reply - 1 - total)) > 0)
        total += (size_t)n;
    reply[total] = '\0';
    close(toParent[0]);
    waitpid(pid, NULL, 0);

    printf("\n  received back from the child:\n");
    for (char *line = strtok(reply, "\n"); line; line = strtok(NULL, "\n")) printf("  %s\n", line);
    return 0;
}
