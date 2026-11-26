#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/wait.h>

int main(void) {
    char *apps[2] = {"sub1", "sub2"};
    pid_t childpid[2];
    int wstatus;
    for (int i = 0; i < 2; i++) {
        childpid[i] = fork();
        if (childpid[i] == -1) {
            perror("fork");
            exit(EXIT_FAILURE);
        }
        if (childpid[i] == 0)
        {
            printf("%d\n", getpid());

            if (execlp(apps[i], "args", NULL) == -1) {
                perror("exec");
                exit(EXIT_FAILURE);
            }
        }
        else 
        {
            printf("%d\n", getpid());
        }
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
    exit(0);
}
