#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/stat.h>
#include <time.h>
#include <errno.h>
#include <sys/time.h>

// #define _POSIX_C_SOURCE 199309L

void setup_timer_ns(unsigned long nanoseconds)
{
    timer_t timerid;
    struct sigevent sev = {0};
    struct itimerspec its = {0};

    sev.sigev_notify = SIGEV_SIGNAL;
    sev.sigev_signo = SIGALRM;
    sev.sigev_value.sival_ptr = &timerid;

    its.it_value.tv_sec = nanoseconds / 1000000000UL;
    its.it_value.tv_nsec = nanoseconds % 1000000000UL;

    if (timer_create(CLOCK_REALTIME, &sev, &timerid) == -1) {
        perror("timer_create");
        exit(EXIT_FAILURE);
    }

    if (timer_settime(timerid, 0, &its, NULL) == -1) {
        perror("timer_settime");
        exit(EXIT_FAILURE);
    }
}

int flag = 1;
void sig_handler(int signal)
{
    flag = 0;
    printf("catch sig: %d, PID: %d\n", signal, getpid());
}

struct sembuf start_prod[2] = { { 0, -1, 0 }, { 2, -1, 0 } };
struct sembuf end_prod[2] = { { 2, 1, 0 }, { 1, 1, 0 } };
struct sembuf start_cons[2] = { { 1, -1, 0 }, { 2, -1, 0 } };
struct sembuf end_cons[2] = { { 2, 1, 0 }, { 0, 1, 0 } };

void producer(int semid, char **prod_ptr, char *symb)
{
    while (flag)
    {
        if (semop(semid, start_prod, 2) == -1)
        {
            if (errno == EINTR && !flag) {
                printf("semop %d SIGALRM \n", getpid());
                exit(1);
            }
                
            printf("semop, %d, errno: %d\n", getpid(), errno);
            exit(1);
        }
        **prod_ptr = *symb;
        printf("producer: %d, %c\n", getpid(), **prod_ptr);
        if (*symb == 'z')
        {
            *symb -= 26;
            (*prod_ptr) -= 26;
        }
        (*prod_ptr)++;
        (*symb)++;
        if (semop(semid, end_prod, 2) == -1)
        {
            printf("semop, %d, errno: %d\n", getpid(), errno);
            exit(1);
        }
    }
}
void consumer(int semid, char **cons_ptr)
{
    while (flag)
    {
        if (semop(semid, start_cons, 2) == -1)
        {
            if (errno == EINTR && !flag) {
                printf("semop SIGALRM\n");
                exit(1);
            }

            printf("semop, %d, errno: %d\n", getpid(), errno);
            exit(1);
        }
        printf("consumer: %d, %c\n", getpid(), **cons_ptr);
        if (**cons_ptr == 'z')
        {
            *cons_ptr -= 26;
        }
        (*cons_ptr)++;
        if (semop(semid, end_cons, 2) == -1)
        {
            printf("semop, %d, errno: %d\n", getpid(), errno);
            exit(1);
        }
    }
}
int main()
{
    const int n = 26;
    const int nprods = 4;
    const int ncons = 6;
    int wstatus;
    key_t key;
    pid_t w;
    pid_t childs[nprods + ncons];
    char *addr;
    int perms = S_IRWXU | S_IRWXG | S_IRWXO;
    int semid;
    int shmid;
    char **cons_ptr;
    char **prod_ptr;
    char *symb;
    
    if (signal(SIGALRM, sig_handler) == (void (*)(int)) -1)
    {
        printf("signal, errno: %d\n", errno);
        exit(1);
    }

    if ((key = ftok("./key.txt", 1)) == -1)
    {
        printf("ftok, errno: %d", errno);
        exit(1);
    }

    if ((semid = semget(key, 3, IPC_CREAT | perms)) == -1)
    {
        printf("semget, errno: %d\n", errno);
        exit(1);
    }

    if (semctl(semid, 0, SETVAL, n) == -1)
    {
        printf("semctl, errno: %d\n", errno);
        exit(1);
    }

    if (semctl(semid, 1, SETVAL, 0)  == -1)
    {
        printf("semctl, errno: %d\n", errno);
        exit(1);
    }

    if (semctl(semid, 2, SETVAL, 1) == -1)
    {
        printf("semctl, errno: %d\n", errno);
        exit(1);
    }

    if ((shmid = shmget(key, _SC_PAGE_SIZE, IPC_CREAT | perms)) == -1)
    {
        printf("shmget, errno: %d\n", errno);
        exit(1);
    }

    addr = shmat(shmid, NULL, 0);
    if (addr == (char *) -1)
    {
        printf("shmat, errno: %d\n", errno);
        exit(1);
    }

    prod_ptr = (char **) addr;
    cons_ptr = (char **)(addr + sizeof(char *));
    symb = (char *) addr + 2 * sizeof(char *);
    *symb = 'a';
    *prod_ptr = symb + 1;
    *cons_ptr = *prod_ptr;

    for (int i = 0; i < 10; ++i)
    {
        if ((childs[i] = fork()) == -1)
        {
            printf("fork, errno: %d\n", errno);
            exit(1);
        }
        else if (childs[i] == 0)
        {
            setup_timer_ns(1000000); 
            if (i % 3 == 0)
                producer(semid, prod_ptr, symb); // 4
            else
                consumer(semid, cons_ptr); // 6
            exit(0);
        }
    }


    for (int i = 0; i < nprods + ncons; ++i)
    {
        w = wait(&wstatus);
        if (w == -1)
        {
            printf("waitpid, errno: %d\n", errno);
            exit(1);
        }
        if (WIFEXITED(wstatus))
            printf("Child: PID = %d exited, wstatus = %d\n", w, WEXITSTATUS(wstatus));
        else if (WIFSIGNALED(wstatus))
            printf("Child: PID = %d killed by signal %d\n", w, WTERMSIG(wstatus));
        else if (WIFSTOPPED(wstatus))
            printf("Child: PID = %d stopped by signal %d\n", w, WSTOPSIG(wstatus));
        else if (WIFCONTINUED(wstatus))
            printf("Child: PID = %d continued\n", w);
    }
    if (semctl(semid, 0, IPC_RMID, NULL) == -1)
    {
        printf("semctl, errno: %d\n", errno);
        exit(1);
    }
    if (shmdt(addr) == -1)
    {
        printf("shmdt, errno: %d\n", errno);
        exit(1);
    }
    if (shmctl(shmid, IPC_RMID, NULL) == -1)
    {
        printf("shmctl, errno: %d\n", errno);
        exit(1);
    }
    return 0;
}