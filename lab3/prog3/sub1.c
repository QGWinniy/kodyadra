#include <stdio.h>
#include <limits.h>
#include <stdlib.h>

int fib(int n);

int main(void)
{
    int fib_ind;

    printf("Введите номер требуемого числа Фибоначчи: ");
    if (scanf("%d", &fib_ind) != 1 || fib_ind < 0)
    {
        printf("Sub1 code exit: %d\n", 1);
        return 1;
    }

    int res_fib;

    res_fib = fib(fib_ind);

    if (res_fib < 0)
    {
        printf("Переполнение INT_MAX\n");
        return 1;
    }

    printf("Число Фибоначчи: %d\n", res_fib);
    return 0;
}

int fib(int n)
{
    int tmp_fib = 0, next_fib = 1;

    for (int i = 0; i < n; i++)
    {
        if (next_fib > INT_MAX - tmp_fib)
        {
            return -1;
        }
        next_fib += tmp_fib;
        tmp_fib = next_fib - tmp_fib;
    }

    return tmp_fib;
}
