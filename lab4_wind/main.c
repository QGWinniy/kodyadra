#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>

#define READERS 3
#define WRITERS 3
#define CYCLES 1000

char symb = 'a' - 1;
int cycles = 0;
volatile LONG active_readers = 0;
volatile LONG waiting_readers = 0;
volatile LONG waiting_writers = 0;
volatile LONG active_writer = 0;
HANDLE can_read;
HANDLE can_write;
HANDLE mutex;
int flag = 1;

void CtrlHandler(int signal_number)
{
    (void)signal_number;
    flag = 0;
    printf("Ctrl-C event\n\n"); 
}

void start_read(void)
{
    InterlockedIncrement(&waiting_readers);

    if (active_writer || waiting_writers > 0) {
        WaitForSingleObject(can_read, INFINITE);
    }
    WaitForSingleObject(mutex, INFINITE);
    InterlockedIncrement(&active_readers);
    InterlockedDecrement(&waiting_readers);
    SetEvent(can_read);
    ReleaseMutex(mutex);
}

void stop_read(void)
{
    InterlockedDecrement(&active_readers);
    if (active_readers == 0)
        SetEvent(can_write);
}

void start_write(void)
{
    InterlockedIncrement(&waiting_writers);
    if (active_readers > 0 || active_writer) {
        
        WaitForSingleObject(can_write, INFINITE);
    }
    InterlockedDecrement(&waiting_writers);
    InterlockedIncrement(&active_writer);
}

void stop_write(void)
{
    ResetEvent(can_write);
    InterlockedDecrement(&active_writer);
    if (waiting_readers > 0)
        SetEvent(can_read);
    else if (waiting_writers > 0)
        SetEvent(can_write);
}

DWORD WINAPI my_writer(LPVOID param)
{
    (void)param;
    while(flag) {
        start_write();
        if (cycles >= CYCLES || !flag) {
            stop_write();
            return 0;
        }

        if (symb == 'z')
            symb = 'a';
        else
            symb++;

        if (symb == 'z')
            cycles++;

        if (flag)
            printf("Writer %lu = %c\n", GetCurrentThreadId(), symb);
        stop_write();
    }
}

DWORD WINAPI my_reader(LPVOID param)
{
    (void)param;
    while(flag) {
        start_read();
        if (cycles >= CYCLES || !flag) {
            stop_read();
            return 0;
        }

        if (symb >= 'a' && flag)
            printf("Reader %lu = %c\n", GetCurrentThreadId(), symb);
        stop_read();
    }
}

int main(void) {
    mutex = CreateMutex(NULL, FALSE, NULL);
    if (mutex == NULL) {
        fprintf(stderr, "CreateMutex failed: %lu\n", GetLastError());
        return 1;
    }
    HANDLE threads[READERS + WRITERS];
    DWORD wres;
    if ((can_read = CreateEvent(NULL, FALSE, FALSE, NULL)) == NULL) {
        perror("CreateEvent");
        ExitProcess(EXIT_FAILURE);
    }    
    if ((can_write = CreateEvent(NULL, TRUE, FALSE, NULL)) == NULL) {
        perror("CreateEvent");
        ExitProcess(EXIT_FAILURE);
    }
    for (int i = 0; i < WRITERS; i++) {
        threads[READERS + i] = CreateThread(NULL, 0, my_writer, NULL, 0, NULL);
        if (threads[READERS + i] == NULL) {
            perror("CreateThread\n");
            ExitProcess(1);
        }
    }

    for (int i = 0; i < READERS; i++) {
        threads[i] = CreateThread(NULL, 0, my_reader, NULL, 0, NULL);
        if (threads[i] == NULL) {
            perror("CreateThread\n");
            ExitProcess(1);
        }
    }

    if (signal(SIGINT, CtrlHandler) == SIG_ERR) {
        fprintf(stderr, "signal\n");
        return 1;
    }
    

    wres = WaitForMultipleObjects(READERS + WRITERS, threads, TRUE, INFINITE);
    if (wres == WAIT_OBJECT_0)
        printf("finished successfully\n");
    else if (wres == WAIT_TIMEOUT) {
        fprintf(stderr, "timeout\n");
        for (int i = 0; i < READERS + WRITERS; i++)
            TerminateThread(threads[i], 0);
    } else {
        perror("WaitForMultipleObjects\n");
        ExitProcess(1);
    }
    for (int i = 0; i < READERS + WRITERS; i++)
        CloseHandle(threads[i]);

    CloseHandle(can_read);
    CloseHandle(can_write);
    CloseHandle(mutex);
    return 0;
}
