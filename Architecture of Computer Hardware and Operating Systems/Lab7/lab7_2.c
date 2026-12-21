/*
 * Лабораторная работа 7.2 (вариант 7) — ПОТОКИ.
 *
 * Задание:
 *   То же, что и ЛР 7.1, но для расчета каждого члена ряда Тейлора
 *   запускается отдельный ПОТОК (а не процесс).
 *
 *   Найти массив значений функции y[i] = sin(2*PI*i/N), i = 0..N-1,
 *   с использованием ряда Тейлора.
 *
 *   Пользователь задаёт значения N и количество n членов ряда Тейлора.
 *   Для расчета каждого члена ряда Тейлора запускается отдельный поток,
 *   и его результат (член ряда) записывается в файл.
 *   Каждый поток выводит на экран свой id и рассчитанное значение ряда.
 *   Головной поток суммирует все члены ряда Тейлора и полученное
 *   значение y[i] записывает в файл.
 *
 * Компиляция:
 *   gcc -Wall -Wextra -O2 -o lab7_2 lab7_2.c -lm -pthread
 *
 * Запуск:
 *   ./lab7_2 <N> <n> [output_file]
 *
 * Пример:
 *   ./lab7_2 16 10 result.txt
 */

#include <errno.h>   /* errno, strerror() */
#include <math.h>    /* sin() */
#include <pthread.h> /* pthread_create(), pthread_join(), pthread_self() */
#include <stdio.h>   /* printf(), fprintf(), fopen() ... */
#include <stdlib.h>  /* atoi(), malloc(), free() */
#include <string.h>  /* strerror(), snprintf() */
#include <unistd.h>  /* syscall(), gettid() (Linux) при необходимости */

/* Число PI. */
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Имя выходного файла по умолчанию. */
#define DEFAULT_OUTPUT_FILE "result_threads.txt"

/*
 * Структура с данными для потока, который считает один член ряда.
 *
 * Потоку в pthread_create передаётся один указатель (void*),
 * поэтому все параметры упаковываем в структуру.
 */
typedef struct
{
    int i;       /* индекс точки y[i] */
    int k;       /* номер члена ряда Тейлора (0-based) */
    int n_terms; /* общее число членов ряда (для информации) */
    double x;    /* аргумент sin(x), x = 2*PI*i/N */
    double term; /* сюда поток запишет вычисленный член ряда */
    int success; /* флаг успеха: 1 — ок, 0 — ошибка */
} ThreadTask;

/* Печатает подсказку по использованию программы. */
static void print_usage(const char *program_name)
{
    fprintf(stderr, "Использование: %s <N> <n> [output_file]\n", program_name);
    fprintf(stderr, "  N           - количество точек (i = 0..N-1)\n");
    fprintf(stderr, "  n           - количество членов ряда Тейлора\n");
    fprintf(stderr, "  output_file - файл для записи y[i] (по умолчанию: %s)\n",
            DEFAULT_OUTPUT_FILE);
}

/*
 * Возвращает идентификатор текущего потока в виде числа для печати.
 *
 * pthread_self() возвращает тип pthread_t (не обязательно число),
 * поэтому для вывода приводим его к unsigned long.
 * (Для учебной лабы этого достаточно; на Linux можно также использовать gettid().)
 */
static unsigned long get_thread_id(void)
{
    return (unsigned long)pthread_self();
}

/* Вычисляет факториал m! в double (чтобы избежать переполнения целых). */
static double factorial(int m)
{
    double result = 1.0;
    for (int i = 2; i <= m; ++i)
    {
        result *= (double)i;
    }
    return result;
}

/*
 * Вычисляет k-й член ряда Тейлора для sin(x):
 *   (-1)^k * x^(2k+1) / (2k+1)!
 */
static double taylor_term(double x, int k)
{
    int power = 2 * k + 1;
    double sign = (k % 2 == 0) ? 1.0 : -1.0;
    double numerator = 1.0;

    for (int i = 0; i < power; ++i)
    {
        numerator *= x;
    }

    return sign * numerator / factorial(power);
}

/* Формирует имя временного файла для хранения одного члена ряда. */
static void make_term_filename(char *buffer, size_t buffer_size, int i, int k)
{
    snprintf(buffer, buffer_size, "term_thread_i%d_k%d.tmp", i, k);
}

/*
 * Записывает значение члена ряда в файл.
 * Возвращает 0 при успехе, -1 при ошибке.
 */
static int write_term_to_file(const char *filename, double value)
{
    FILE *file = fopen(filename, "w");
    if (file == NULL)
    {
        fprintf(stderr, "Поток ID=%lu: не удалось открыть файл '%s': %s\n",
                get_thread_id(), filename, strerror(errno));
        return -1;
    }

    if (fprintf(file, "%.16f\n", value) < 0)
    {
        fprintf(stderr, "Поток ID=%lu: ошибка записи в '%s': %s\n",
                get_thread_id(), filename, strerror(errno));
        fclose(file);
        return -1;
    }

    if (fclose(file) != 0)
    {
        fprintf(stderr, "Поток ID=%lu: ошибка закрытия '%s': %s\n",
                get_thread_id(), filename, strerror(errno));
        return -1;
    }

    return 0;
}

/* Читает значение члена ряда из файла. Возвращает 0 при успехе, -1 при ошибке. */
static int read_term_from_file(const char *filename, double *value)
{
    FILE *file = fopen(filename, "r");
    if (file == NULL)
    {
        fprintf(stderr, "Ошибка: не удалось открыть файл '%s': %s\n",
                filename, strerror(errno));
        return -1;
    }

    if (fscanf(file, "%lf", value) != 1)
    {
        fprintf(stderr, "Ошибка: не удалось прочитать значение из '%s'\n", filename);
        fclose(file);
        return -1;
    }

    fclose(file);
    return 0;
}

/* Удаляет временный файл. */
static void remove_term_file(const char *filename)
{
    if (remove(filename) != 0)
    {
        fprintf(stderr, "Предупреждение: не удалось удалить '%s': %s\n",
                filename, strerror(errno));
    }
}

/*
 * Функция потока: вычисляет один член ряда Тейлора.
 *
 * arg — указатель на ThreadTask.
 *
 * Поток:
 *   - вычисляет k-й член ряда;
 *   - печатает свой id и рассчитанное значение;
 *   - записывает результат (член ряда) в файл;
 *   - завершает работу через pthread_exit()/return.
 */
static void *thread_compute_term(void *arg)
{
    ThreadTask *task = (ThreadTask *)arg;

    /* Вычисляем член ряда. */
    task->term = taylor_term(task->x, task->k);
    task->success = 1;

    /* Выводим идентификатор потока и рассчитанное значение члена ряда. */
    printf("[Поток] ID=%lu, i=%d, k=%d, член ряда = %.16f\n",
           get_thread_id(), task->i, task->k, task->term);
    fflush(stdout);

    /* Записываем результат (член ряда) во временный файл. */
    char filename[256];
    make_term_filename(filename, sizeof(filename), task->i, task->k);

    if (write_term_to_file(filename, task->term) != 0)
    {
        task->success = 0;
    }

    return NULL;
}

/*
 * Вычисляет y[i] = sin(2*PI*i/N) с использованием n потоков (по одному на член ряда).
 *
 * Головной поток:
 *   - создаёт n рабочих потоков;
 *   - ждёт их завершения (pthread_join);
 *   - суммирует члены ряда из файлов;
 *   - возвращает итоговое значение y[i].
 */
static int compute_y_threads(int i, int N, int n, double *y_value)
{
    double x = 2.0 * M_PI * (double)i / (double)N;

    /* Массив идентификаторов потоков. */
    pthread_t *threads = (pthread_t *)malloc((size_t)n * sizeof(pthread_t));
    /* Массив задач (по одной на поток). */
    ThreadTask *tasks = (ThreadTask *)malloc((size_t)n * sizeof(ThreadTask));

    if (threads == NULL || tasks == NULL)
    {
        fprintf(stderr, "Ошибка: недостаточно памяти.\n");
        free(threads);
        free(tasks);
        return -1;
    }

    /* 1) Создаём отдельный поток для каждого члена ряда Тейлора. */
    for (int k = 0; k < n; ++k)
    {
        tasks[k].i = i;
        tasks[k].k = k;
        tasks[k].n_terms = n;
        tasks[k].x = x;
        tasks[k].term = 0.0;
        tasks[k].success = 0;

        int rc = pthread_create(&threads[k], NULL, thread_compute_term, &tasks[k]);
        if (rc != 0)
        {
            /*
             * pthread_create возвращает код ошибки (не устанавливает errno).
             * Используем strerror(rc) для понятного сообщения.
             */
            fprintf(stderr, "Ошибка pthread_create() для i=%d, k=%d: %s\n",
                    i, k, strerror(rc));
            tasks[k].success = 0;
            /* Помечаем поток как не созданный. */
            threads[k] = (pthread_t)0;
        }
    }

    /* 2) Ожидаем завершения всех потоков. */
    for (int k = 0; k < n; ++k)
    {
        /* Пропускаем потоки, которые не были созданы. */
        if (threads[k] == (pthread_t)0)
        {
            continue;
        }

        int rc = pthread_join(threads[k], NULL);
        if (rc != 0)
        {
            fprintf(stderr, "Ошибка pthread_join() для k=%d: %s\n", k, strerror(rc));
        }
    }

    /* 3) Головной поток суммирует все члены ряда Тейлора. */
    double sum = 0.0;
    for (int k = 0; k < n; ++k)
    {
        char filename[256];
        make_term_filename(filename, sizeof(filename), i, k);

        double term = 0.0;
        if (read_term_from_file(filename, &term) == 0)
        {
            sum += term;
            remove_term_file(filename);
        }
        else
        {
            remove_term_file(filename);
            free(threads);
            free(tasks);
            return -1;
        }
    }

    free(threads);
    free(tasks);

    *y_value = sum;
    return 0;
}

int main(int argc, char *argv[])
{
    /* Проверка аргументов командной строки. */
    if (argc < 3 || argc > 4)
    {
        print_usage(argv[0]);
        return 1;
    }

    int N = atoi(argv[1]); /* количество точек */
    int n = atoi(argv[2]); /* количество членов ряда Тейлора */
    const char *output_filename = (argc == 4) ? argv[3] : DEFAULT_OUTPUT_FILE;

    if (N <= 0)
    {
        fprintf(stderr, "Ошибка: N должно быть положительным целым числом.\n");
        return 1;
    }
    if (n <= 0)
    {
        fprintf(stderr, "Ошибка: n (число членов ряда) должно быть положительным.\n");
        return 1;
    }

    /* Открываем файл для записи итоговых значений y[i]. */
    FILE *output = fopen(output_filename, "w");
    if (output == NULL)
    {
        fprintf(stderr, "Ошибка: не удалось открыть файл '%s': %s\n",
                output_filename, strerror(errno));
        return 1;
    }

    printf("Вычисление y[i] = sin(2*PI*i/N), i=0..%d, N=%d, членов ряда n=%d\n",
           N - 1, N, n);
    printf("Режим: ПОТОКИ (pthread). Результат: %s\n\n", output_filename);

    fprintf(output, "# y[i] = sin(2*PI*i/%d), i=0..%d, членов ряда n=%d\n", N, N - 1, n);
    fprintf(output, "# i\t x\t\t y[i] (ряд Тейлора)\t sin(x) (проверка)\n");

    /* Для каждого i вычисляем y[i], запуская n потоков на члены ряда. */
    for (int i = 0; i < N; ++i)
    {
        double x = 2.0 * M_PI * (double)i / (double)N;
        double y_value = 0.0;

        printf("=== Вычисление y[%d], x = 2*PI*%d/%d = %.10f ===\n", i, i, N, x);

        if (compute_y_threads(i, N, n, &y_value) != 0)
        {
            fprintf(stderr, "Ошибка при вычислении y[%d].\n", i);
            fclose(output);
            return 1;
        }

        /* Головной поток записывает полученное значение y[i] в файл. */
        fprintf(output, "%d\t%.10f\t%.16f\t%.16f\n",
                i, x, y_value, sin(x));
        fflush(output);

        printf("Головной поток ID=%lu: y[%d] = %.16f (проверка sin(x)=%.16f)\n\n",
               get_thread_id(), i, y_value, sin(x));
    }

    if (fclose(output) != 0)
    {
        fprintf(stderr, "Ошибка при закрытии файла '%s': %s\n",
                output_filename, strerror(errno));
        return 1;
    }

    printf("Готово. Результаты записаны в '%s'.\n", output_filename);
    return 0;
}