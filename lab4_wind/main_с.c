#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

#define READERS 3
#define WRITERS 3
#define CYCLES 2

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

WINAPI CtrlHandler(DWORD fdwCtrlType) // убрать функцию если версия 1 2 3
{ 
    if (fdwCtrlType == CTRL_C_EVENT) 
    { 
        printf("Ctrl-C event\n\n"); 
        flag = 0; 
    } 
} 

void start_read(void)
{
    InterlockedIncrement(&waiting_readers);

    if (active_writer || waiting_writers > 0) {
        WaitForSingleObject(can_read, INFINITE);
    }
    WaitForSingleObject(mutex, INFINITE); // убрать если 1 версия
    InterlockedIncrement(&active_readers);
    InterlockedDecrement(&waiting_readers);
    SetEvent(can_read);
    ReleaseMutex(mutex); // убрать если 1 версия
}

void stop_read(void)
{
    WaitForSingleObject(mutex, INFINITE); // убрать если 1 версия
    InterlockedDecrement(&active_readers);
    if (active_readers == 0)
        SetEvent(can_write);
    ReleaseMutex(mutex); // убрать если 1 версия
}

void start_write(void)
{
    ResetEvent(can_write); // ручной сброс; убрать для версий 1 2
    InterlockedIncrement(&waiting_writers);
    if (active_readers > 0 || active_writer) {
        
        WaitForSingleObject(can_write, INFINITE);
    }
    WaitForSingleObject(mutex, INFINITE); // убрать если 1 версия
    InterlockedDecrement(&waiting_writers);
    InterlockedIncrement(&active_writer);
    ReleaseMutex(mutex); // убрать если 1 версия
}

void stop_write(void)
{
    WaitForSingleObject(mutex, INFINITE); // убрать если 1 версия
    InterlockedDecrement(&active_writer);
    if (waiting_readers > 0)
        SetEvent(can_read);
    else if (waiting_writers > 0)
        SetEvent(can_write);
    ReleaseMutex(mutex); // убрать если 1 версия
}

DWORD WINAPI my_writer(LPVOID param)
{
    (void)param;
    while(flag) { // поставить while(true) для версий 1 2 3
        start_write(); // начало критической секции
        if (cycles >= CYCLES) {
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
        stop_write(); // конец критической секции
    }
}

DWORD WINAPI my_reader(LPVOID param)
{
    (void)param;
    while(flag) {  // поставить while(true) для версий 1 2 3
        start_read(); // начало критической секции
        if (cycles >= CYCLES) {
            stop_read();
            return 0;
        }

        if (symb >= 'a' && fl)
            printf("Reader %lu = %c\n", GetCurrentThreadId(), symb);
        stop_read(); // конец критической секции
    }
}

int main(void) {
    HANDLE threads[READERS + WRITERS];
    DWORD wres;
    if ((can_read = CreateEvent(NULL, FALSE, FALSE, NULL)) == NULL) {
        perror("CreateEvent");
        ExitProcess(EXIT_FAILURE);
    }    
    if ((can_write = CreateEvent(NULL, TRUE, FALSE, NULL)) == NULL) { // TRUE - ручной сброс для если версия 1 2 поставьте FALSE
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

    if (SetConsoleCtrlHandler(CtrlHandler, TRUE) == NULL) // убрать для версий 1 2 3
    { 
        perror("CtrlHandler"); 
        exit(1); 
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
    return 0;
}
