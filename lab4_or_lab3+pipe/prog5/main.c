#include <unistd.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdbool.h>
#include <signal.h>

bool fl = false;

void signal_handler(int signal)
{
    printf("catch sig: %d\n", signal);
    fl = true;
}

int main(void)
{
    pid_t childpid[2];
    int fd[2];
    char *messages[2] = { "aaa", "bbbbbbbbbb" };
    int wstatus;
    if (signal(SIGINT, signal_handler) == SIG_ERR)
    {
        perror("signal\n");
        exit(1);
    }
    sleep(2);
    if (pipe(fd) == -1)
    {
        perror("pipe\n");
        exit(1);
    }
    for (int i = 0; i < 2; ++i)
    {
        childpid[i] = fork();
        if (childpid[i] == -1)
        {
            perror("fork\n");
            exit(1);
        }
        else if (childpid[i] == 0)
        {
            printf("%d\n", getpid());
            if (fl)
            {
                close(fd[0]);
                write(fd[1], messages[i], strlen(messages[i]));
                printf("Sent %s\n", messages[i]);
            }
            else
            {
                printf("No signal\n");
            }
            exit(0);
        }
        else
        {
            printf("%d\n", getpid());
        }
    }
    for (int i = 0; i < 2; ++i)
    {
        close(fd[1]);
        size_t message_length = strlen(messages[i]);
        char *message = calloc(message_length, sizeof(char));
        ssize_t read_size = read(fd[0], message, message_length);
        printf("Read %ld bytes: %s\n", read_size, message);
        free(message);
    }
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
    return 0;
}
