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
#include <string.h>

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

#define WAIT_WRITERS 0
#define WAIT_READERS 1
#define ACTIVE_WRITER 2
#define ACTIVE_READERS 3

struct sembuf start_read[] = {
    {WAIT_READERS, 1, 0},
    {ACTIVE_WRITER, 0, 0},
    {WAIT_WRITERS, 0, 0},
    {WAIT_READERS, -1, 0},
    {ACTIVE_READERS, 1, 0},
};

struct sembuf stop_read[] = {
    {ACTIVE_READERS, -1, 0}
};

struct sembuf start_write[] = {
    {WAIT_WRITERS, 1, 0},
    {ACTIVE_READERS, 0, 0},
    {ACTIVE_WRITER, 0, 0},
    {WAIT_WRITERS, -1, 0},
    {ACTIVE_WRITER, 1, 0}
};

struct sembuf stop_write[] = {
    {ACTIVE_WRITER, -1, 0}
};

int flag = 1;

void sig_handler(int signal) {
    flag = 0;
    printf("catch sig: %d\n", signal);
}


void reader(key_t semfd, char *var) {
    srand(getpid());
    while (flag) {
        if (semop(semfd, start_read, 5) == -1) {
            if (errno == EINTR && !flag) {
                printf("errno EINTR: PID %d\n", getpid());
                exit(1);
            }
            printf("semop: %s\n", strerror(errno));
            exit(1);
        }

        printf("reader: %d read %c\n", getpid(), *var);

        if (semop(semfd, stop_read, 1) == -1) {
            printf("semop: %s\n", strerror(errno));
            exit(1);
        }
    }
}

void writer(key_t semfd, char *var) {
    srand(getpid());
    while (flag) {
        if (semop(semfd, start_write, 5) == -1) {
            if (errno == EINTR && !flag) {
                printf("errno EINTR: PID %d\n", getpid());
                exit(1);
            }
            printf("semop: %s\n", strerror(errno));
            exit(1);
        }
        // if (var == '\0') {
        //     var = 'a';
        // }
        (*var)++;
        if (*var == 'z' + 1)
            *var = 'a';

        printf("writer: %d wrote %c\n", getpid(), *var);

        if (semop(semfd, stop_write, 1) == -1) {
            printf("semop: %s\n", strerror(errno));
            exit(1);
        }
    }
}

int main(void) {
    int readers = 4;
    int writers = 6;
    int status;
    pid_t wchild;
    pid_t childs[readers + writers];
    int perms = S_IRWXU | S_IRWXG | S_IRWXO;
    char *addr;
    key_t key;
    int semfd;
    int shmfd;

    if (signal(SIGALRM, sig_handler) == (void (*)(int)) -1) {
        printf("signal: %s\n", strerror(errno));
        exit(1);
    }

    key = ftok("./key.txt", 1);
    if (key == -1) {
        printf("ftok: %s\n", strerror(errno));
        exit(1);
    }

    semfd = semget(IPC_PRIVATE, 4, IPC_CREAT | perms);
    if (semfd == -1) {
        printf("semget: %s\n", strerror(errno));
        exit(1);
    }

    if (semctl(semfd, 3, SETVAL, 0) == -1) {
        printf("semctl: %s\n", strerror(errno));
        exit(1);
    }

    if (semctl(semfd, 2, SETVAL, 0) == -1) {
        printf("semctl: %s\n", strerror(errno));
        exit(1);
    }
    if (semctl(semfd, 0, SETVAL, 0) == -1) {
        printf("semctl: %s\n", strerror(errno));
        exit(1);
    }
    if (semctl(semfd, 1, SETVAL, 0) == -1) {
        printf("semctl: %s\n", strerror(errno));
        exit(1);
    }

    shmfd = shmget(IPC_PRIVATE, getpagesize(), IPC_CREAT | perms);
    if (shmfd == -1) {
        printf("shmget: %s\n", strerror(errno));
        return 1;
    }

    addr = shmat(shmfd, NULL, 0);
    if (addr == (void *)-1) {
        printf("shmat: %s\n", strerror(errno));
        exit(1);
    }
    *addr = 'a' - 1;
    // printf("writer: %d wrote %c\n", getpid(), *addr);

    for (int i = 0; i < writers; ++i) {
        if ((childs[i] = fork()) == -1) {
            printf("fork: %s\n", strerror(errno));
            exit(1);
        }
        if (childs[i] == 0) {
            setup_timer_ns(1000000);
            writer(semfd, addr); // 6
            exit(0);
        }
    }

    for (int i = 0; i < readers; ++i) {
        if ((childs[i] = fork()) == -1) {
            printf("fork: %s\n", strerror(errno));
            exit(1);
        }
        if (childs[i] == 0) {
            setup_timer_ns(1000000);
            reader(semfd, addr); // 4
            exit(0);
        }
    }

    for (int i = 0; i < readers + writers; ++i) {
        errno = 0;
        wchild = wait(&status);
        if (wchild == -1) {
            printf("wait: %s\n", strerror(errno));
        } else {
            if (WIFEXITED(status))
                printf("wchild: PID = %d, status = %d\n", wchild, WEXITSTATUS(status));
            else if (WIFSIGNALED(status))
                printf("wchild: PID = %d, status = %d\n", wchild, WTERMSIG(status));
            else if (WIFSTOPPED(status))
                printf("wchild: PID = %d, status = %d\n", wchild, WSTOPSIG(status));
            else
                printf("wchild: PID = %d, unknown status\n", wchild);
        }
    }

    if (shmdt(addr) == -1) {
        printf("shmdt: %s\n", strerror(errno));
        exit(1);
    }

    if (shmctl(shmfd, IPC_RMID, 0) == -1) {
        printf("shmctl: %s\n", strerror(errno));
        exit(1);
    }

    if (semctl(semfd, 0, IPC_RMID) == -1) {
        printf("semctl: %s\n", strerror(errno));
        exit(1);
    }

    exit(0);
}
