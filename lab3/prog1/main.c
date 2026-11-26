#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>

int main(void) 
{
    pid_t children[2];
    for (int i = 0; i < 2; i++) 
    {
        children[i] = fork();
        if (children[i] == -1 )
        {
            perror("fork");
            exit(EXIT_FAILURE);
        }
        else if (children[i] == 0)
        {
            printf("%d, PPID=%d, PGID=%d\n", getpid(), getppid(), getpgrp());
            sleep(2);
            printf("%d, PPID=%d, PGID=%d\n", getpid(), getppid(), getpgrp());
            exit(0);
        }
    }
    for (int i = 0; i < 2; i++) 
        printf("%d, CHILDPID=%d, PGID=%d\n", getpid(), children[i], getpgrp());
    exit(0);
}
