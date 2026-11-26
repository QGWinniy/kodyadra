#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>

int scan_array_untill(int arr[], size_t *arr_size, size_t max_array_size);

void print_array(int arr[], size_t arr_size);

void bubble_sort(int arr[], size_t arr_size);

int main(void)
{
    int arr[10];

    size_t arr_size = 10;

    printf("Введите элементы массива в одну строку (для завершения введите end): ");

    int rc = scan_array_untill(arr, &arr_size, 10);

    if (rc == 0)
    {
        return 1;
    }

    bubble_sort(arr, arr_size);

    printf("Отсортированный массив: ");
    print_array(arr, arr_size);
    printf("\n");

    if (rc == 100)
        return 1;

    return 1;
}

int scan_array_untill(int arr[], size_t *arr_size, size_t max_array_size)
{
    size_t tmp_size = 0;

    int tmp_num;

    int rc = scanf("%d", &tmp_num);

    while (rc == 1 && tmp_size < max_array_size)
    {
        arr[tmp_size] = tmp_num;
        rc = scanf("%d", &tmp_num);
        tmp_size++;
    }

    if (tmp_size == 0)
        return 0;

    *arr_size = tmp_size;
    if (tmp_size == 10 && rc == 1)
        return 100;

    return 1;
}

void print_array(int arr[], size_t arr_size)
{
    for (size_t i = 0; i < arr_size; i++)
        printf("%d ", arr[i]);
}

void bubble_sort(int arr[], size_t arr_size)
{
    int swap_flag = 0;

    for (size_t i = 0; i < arr_size && !swap_flag; i++)
    {
        swap_flag = 1;
        for (size_t j = 0; j < arr_size - i - 1; j++)
            if (arr[j] > arr[j + 1])
            {
                int tmp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = tmp;
                swap_flag = 0;
            }
    }
}
