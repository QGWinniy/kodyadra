#include <stdio.h>
#include <err.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(void) {
    pid_t childpid[2];
    int fd[2];
    char *message[2] = {"aaa", "bbbbbbbbb"};
    int wstatus;
    if (pipe(fd) == -1) {
        err(EXIT_FAILURE, "pipe");
    }
    for (int i = 0; i < 2; i++) {
        childpid[i] = fork();
        if (childpid[i] == -1) {
            perror("fork");
            exit(1);
        }
        if (childpid[i] == 0) { 
            printf("%d\n", getpid());
            if (close(fd[0]) == -1)
                perror("close");
            write(fd[1], message[i], strlen(message[i]) + 1);
            exit(0);
        }
        else
        {
            printf("%d\n", getpid());
        }
    }

    if (close(fd[1]) == -1)
        perror("close");
    for (int i = 0; i < 2 + 1; i++) {  
        size_t message_length = strlen(message[1]);
        char *message = calloc(message_length, sizeof(char));
        read(fd[0], message, message_length);
        printf("%s\n", message);
        free(message);
    }
    if (close(fd[0]) == -1)
        perror("close");
    for (int i = 0; i < 2; i++) {
        waitpid(childpid[i], &wstatus, 0);
        if (wstatus == -1) {
            perror("waitpid");
            exit(EXIT_FAILURE);
        }
        if (WIFEXITED(wstatus)) {
            printf("exited, status=%d\n", WEXITSTATUS(wstatus));
        } else if (WIFSIGNALED(wstatus)) {
            printf("killed by signal %d\n", WTERMSIG(wstatus));
        } else if (WIFSTOPPED(wstatus)) {
            printf("stopped by signal %d\n", WSTOPSIG(wstatus));
        } else if (WIFCONTINUED(wstatus)) {
            printf("continued\n");
        }
    }
    exit(0);
}
