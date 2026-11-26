#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>

int main(void) 
{
    pid_t children[2];
    int wstatus = 0;
    pid_t childpid = 0;
    for (int i = 0; i < 2; i++) 
    {
        children[i] = fork();

        if (children[i] == -1) 
        {
            perror("fork");
            exit(EXIT_FAILURE);
        } 
        else if (children[i] == 0) 
        {
            printf("%d\n", getpid());
            if (i == 0)
                sleep(15);
            exit(EXIT_SUCCESS);
        } 
        else 
        {
            printf("%d, %d, %d\n", getpid(), children[i], getpgrp());
        }
    }
    while (childpid != -1) 
    {
        childpid = wait(&wstatus);
        if (childpid == -1) 
        {
            if (errno == ECHILD) 
                break;
            printf("Error: %d\n", wstatus);
            exit(EXIT_FAILURE);
        }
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
    exit(EXIT_SUCCESS);
}
