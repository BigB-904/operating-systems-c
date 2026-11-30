// mysh: a small Unix shell that puts the process, IPC and signal concepts
// together in the classic read -> parse -> fork -> exec -> wait loop.
//
// Supports
//   programs with arguments      ls -l /tmp
//   built-ins                    cd, pwd, history, help, exit
//   redirection                  sort < in.txt > out.txt,  echo hi >> log.txt
//   one pipe                     ls /etc | wc -l
//   background jobs              sleep 5 &
// Tokens are separated by spaces, so write  ls > out.txt  rather than  ls>out.txt.
#define _GNU_SOURCE
#include <fcntl.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_ARGS 64
#define HISTORY_SIZE 50

typedef struct {
    char *argv[MAX_ARGS];
    char *inputFile;   // < file
    char *outputFile;  // > file or >> file
    bool append;
} Command;

static char *history[HISTORY_SIZE];
static int historyCount = 0;

static void addHistory(const char *line) {
    if (historyCount == HISTORY_SIZE) {  // drop the oldest entry
        free(history[0]);
        memmove(history, history + 1, (HISTORY_SIZE - 1) * sizeof history[0]);
        historyCount--;
    }
    history[historyCount++] = strdup(line);
}

// Splits one command (no '|') into arguments and redirections.
static bool parseCommand(char *text, Command *cmd) {
    memset(cmd, 0, sizeof *cmd);
    int argc = 0;
    char *save = NULL;
    for (char *tok = strtok_r(text, " \t", &save); tok; tok = strtok_r(NULL, " \t", &save)) {
        if (strcmp(tok, "<") == 0 || strcmp(tok, ">") == 0 || strcmp(tok, ">>") == 0) {
            char *file = strtok_r(NULL, " \t", &save);
            if (!file) {
                fprintf(stderr, "mysh: syntax error: missing file name after '%s'\n", tok);
                return false;
            }
            if (tok[0] == '<') {
                cmd->inputFile = file;
            } else {
                cmd->outputFile = file;
                cmd->append = (tok[1] == '>');
            }
        } else if (argc < MAX_ARGS - 1) {
            cmd->argv[argc++] = tok;
        }
    }
    cmd->argv[argc] = NULL;
    return true;
}

// Runs in the child: apply redirections, then replace this process with the program.
static void execCommand(const Command *cmd) {
    if (cmd->inputFile) {
        int fd = open(cmd->inputFile, O_RDONLY);
        if (fd == -1) {
            perror(cmd->inputFile);
            _exit(1);
        }
        dup2(fd, STDIN_FILENO);
        close(fd);
    }
    if (cmd->outputFile) {
        int fd = open(cmd->outputFile, O_WRONLY | O_CREAT | (cmd->append ? O_APPEND : O_TRUNC), 0644);
        if (fd == -1) {
            perror(cmd->outputFile);
            _exit(1);
        }
        dup2(fd, STDOUT_FILENO);
        close(fd);
    }
    signal(SIGINT, SIG_DFL);  // the shell ignores Ctrl+C, but the programs it runs should not
    execvp(cmd->argv[0], cmd->argv);
    fprintf(stderr, "mysh: %s: command not found\n", cmd->argv[0]);
    _exit(127);
}

// Built-ins must run inside the shell itself: a child can't change the shell's directory.
static bool runBuiltin(const Command *cmd, bool *shouldExit) {
    const char *name = cmd->argv[0];
    if (strcmp(name, "exit") == 0) {
        *shouldExit = true;
    } else if (strcmp(name, "cd") == 0) {
        const char *dir = cmd->argv[1] ? cmd->argv[1] : getenv("HOME");
        if (!dir || chdir(dir) == -1) perror("cd");
    } else if (strcmp(name, "pwd") == 0) {
        char buf[4096];
        if (getcwd(buf, sizeof buf)) printf("%s\n", buf);
        else perror("pwd");
    } else if (strcmp(name, "history") == 0) {
        for (int i = 0; i < historyCount; i++) printf("%4d  %s\n", i + 1, history[i]);
    } else if (strcmp(name, "help") == 0) {
        printf("Built-ins: cd [dir], pwd, history, help, exit\n"
               "Also: cmd args, cmd < in, cmd > out, cmd >> out, cmd1 | cmd2, cmd &\n");
    } else {
        return false;
    }
    return true;
}

// Collect finished background jobs so they don't linger as zombies.
static void reapBackgroundJobs(void) {
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0)
        printf("[done] %d (exit %d)\n", pid, WIFEXITED(status) ? WEXITSTATUS(status) : -1);
}

static pid_t spawn(const Command *cmd, int inFd, int outFd, int closeFd) {
    pid_t pid = fork();
    if (pid == 0) {
        if (closeFd != -1) close(closeFd);
        if (inFd != -1) {
            dup2(inFd, STDIN_FILENO);
            close(inFd);
        }
        if (outFd != -1) {
            dup2(outFd, STDOUT_FILENO);
            close(outFd);
        }
        execCommand(cmd);
    }
    if (pid < 0) perror("fork");
    return pid;
}

static void execute(char *line, bool *shouldExit) {
    size_t len = strlen(line);
    while (len > 0 && (line[len - 1] == ' ' || line[len - 1] == '\t')) line[--len] = '\0';
    bool background = (len > 0 && line[len - 1] == '&');
    if (background) line[--len] = '\0';

    Command left, right;
    char *bar = strchr(line, '|');
    if (bar) {
        *bar = '\0';
        if (strchr(bar + 1, '|')) {
            fprintf(stderr, "mysh: only one pipe is supported\n");
            return;
        }
        if (!parseCommand(line, &left) || !parseCommand(bar + 1, &right)) return;
        if (!left.argv[0] || !right.argv[0]) {
            fprintf(stderr, "mysh: syntax error near '|'\n");
            return;
        }
    } else {
        if (!parseCommand(line, &left) || !left.argv[0]) return;
        if (!background && runBuiltin(&left, shouldExit)) return;
    }

    fflush(stdout);
    pid_t pids[2];
    int count = 0;
    if (!bar) {
        pids[count++] = spawn(&left, -1, -1, -1);
    } else {
        int fd[2];
        if (pipe(fd) == -1) {
            perror("pipe");
            return;
        }
        pids[count++] = spawn(&left, -1, fd[1], fd[0]);   // writes into the pipe
        pids[count++] = spawn(&right, fd[0], -1, fd[1]);  // reads from the pipe
        close(fd[0]);
        close(fd[1]);
    }

    if (background) {
        printf("[background] %d\n", pids[count - 1]);
        return;
    }
    for (int i = 0; i < count; i++)
        if (pids[i] > 0) waitpid(pids[i], NULL, 0);
}

int main(void) {
    signal(SIGINT, SIG_IGN);  // Ctrl+C stops the running program, not the shell
    bool interactive = isatty(STDIN_FILENO);
    printf("mysh: a tiny Unix shell. Type 'help' for commands, 'exit' to quit.\n");

    char *line = NULL;
    size_t capacity = 0;
    bool shouldExit = false;
    while (!shouldExit) {
        reapBackgroundJobs();
        char cwd[4096];
        printf("mysh:%s$ ", getcwd(cwd, sizeof cwd) ? cwd : "?");
        fflush(stdout);

        ssize_t n = getline(&line, &capacity, stdin);
        if (n == -1) {  // Ctrl+D or end of a script
            printf("\n");
            break;
        }
        if (n > 0 && line[n - 1] == '\n') line[n - 1] = '\0';
        if (!interactive) {  // echo commands when reading from a script
            printf("%s\n", line);
            fflush(stdout);
        }
        if (line[0] == '\0') continue;

        addHistory(line);
        execute(line, &shouldExit);
    }

    free(line);
    for (int i = 0; i < historyCount; i++) free(history[i]);
    return 0;
}
