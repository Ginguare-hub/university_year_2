/*
 * Лабораторная работа 7.1 (вариант 7) — ПРОЦЕССЫ.
 *
 * Задание:
 *   Найти массив значений функции y[i] = sin(2*PI*i/N), i = 0..N-1,
 *   с использованием ряда Тейлора.
 *
 *   Пользователь задаёт значения N и количество n членов ряда Тейлора.
 *   Для расчета каждого члена ряда Тейлора запускается отдельный процесс,
 *   и его результат (член ряда) записывается в файл.
 *   Каждый процесс выводит на экран свой id и рассчитанное значение ряда.
 *   Головной процесс суммирует все члены ряда Тейлора и полученное
 *   значение y[i] записывает в файл.
 *
 * Компиляция c -lm
 *
 *   ./lab7_1 <N> <n> [output_file]
 */

#include <errno.h>     /* errno, strerror() — описание ошибок */
#include <math.h>      /* sin(), fabs() (для справки/проверки) */
#include <stdio.h>     /* printf(), fprintf(), fopen(), fscanf() и т.д. */
#include <stdlib.h>    /* atoi(), atof(), malloc(), free(), exit() */
#include <string.h>    /* strerror(), snprintf() */
#include <sys/types.h> /* pid_t */
#include <sys/wait.h>  /* waitpid() */
#include <unistd.h>    /* fork(), getpid() */

/* Число PI. Определяем сами для переносимости (M_PI есть не везде). */
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Имя выходного файла по умолчанию. */
#define DEFAULT_OUTPUT_FILE "result_processes.txt"

/*
 * Печатает подсказку по использованию программы.
 * program_name — argv[0], имя исполняемого файла.
 */
static void print_usage(const char *program_name)
{
    fprintf(stderr, "Использование: %s <N> <n> [output_file]\n", program_name);
    fprintf(stderr, "  N           - количество точек (i = 0..N-1)\n");
    fprintf(stderr, "  n           - количество членов ряда Тейлора\n");
    fprintf(stderr, "  output_file - файл для записи y[i] (по умолчанию: %s)\n",
            DEFAULT_OUTPUT_FILE);
}

/*
 * Вычисляет факториал числа m (m!).
 * Используем double, потому что факториал быстро растёт и выходит
 * за пределы целых типов.
 */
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
 * Вычисляет один член ряда Тейлора для sin(x).
 *
 * Ряд Тейлора для синуса:
 *   sin(x) = x - x^3/3! + x^5/5! - ... + (-1)^k * x^(2k+1) / (2k+1)!
 *
 * k — номер члена (начиная с 0).
 * x — аргумент синуса.
 *
 * Возвращает значение k-го члена ряда.
 */
static double taylor_term(double x, int k)
{
    int power = 2 * k + 1;                   /* степень: 1, 3, 5, ... */
    double sign = (k % 2 == 0) ? 1.0 : -1.0; /* (-1)^k */
    double numerator = 1.0;

    /* Вычисляем x^(2k+1). */
    for (int i = 0; i < power; ++i)
    {
        numerator *= x;
    }

    return sign * numerator / factorial(power);
}

/*
 * Формирует имя временного файла для хранения одного члена ряда.
 *
 * i — индекс точки y[i];
 * k — номер члена ряда;
 * buffer/buffer_size — куда записать имя файла.
 *
 * Каждый член пишется в отдельный файл, чтобы процессы не конфликтовали
 * при записи (нет гонки за один и тот же файл).
 */
static void make_term_filename(char *buffer, size_t buffer_size, int i, int k)
{
    snprintf(buffer, buffer_size, "term_i%d_k%d.tmp", i, k);
}

/*
 * Записывает значение члена ряда в временный файл.
 *
 * filename — имя файла;
 * value    — значение члена ряда.
 *
 * Возвращает 0 при успехе, -1 при ошибке.
 */
static int write_term_to_file(const char *filename, double value)
{
    FILE *file = fopen(filename, "w");
    if (file == NULL)
    {
        fprintf(stderr, "Процесс PID=%ld: не удалось открыть файл '%s': %s\n",
                (long)getpid(), filename, strerror(errno));
        return -1;
    }

    /*
     * Пишем значение с высокой точностью, чтобы при чтении сумма
     * получилась максимально точной.
     */
    if (fprintf(file, "%.16f\n", value) < 0)
    {
        fprintf(stderr, "Процесс PID=%ld: ошибка записи в файл '%s': %s\n",
                (long)getpid(), filename, strerror(errno));
        fclose(file);
        return -1;
    }

    if (fclose(file) != 0)
    {
        fprintf(stderr, "Процесс PID=%ld: ошибка закрытия файла '%s': %s\n",
                (long)getpid(), filename, strerror(errno));
        return -1;
    }

    return 0;
}

/*
 * Читает значение члена ряда из временного файла.
 *
 * filename — имя файла;
 * value    — указатель, куда сохранить прочитанное значение.
 *
 * Возвращает 0 при успехе, -1 при ошибке.
 */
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
        fprintf(stderr, "Ошибка: не удалось прочитать значение из '%s'\n",
                filename);
        fclose(file);
        return -1;
    }

    fclose(file);
    return 0;
}

/*
 * Удаляет временный файл члена ряда.
 * Ошибка удаления не критична, но выводим предупреждение.
 */
static void remove_term_file(const char *filename)
{
    if (remove(filename) != 0)
    {
        fprintf(stderr, "Предупреждение: не удалось удалить временный файл '%s': %s\n",
                filename, strerror(errno));
    }
}

/*
 * Вычисляет y[i] = sin(2*PI*i/N) с помощью ряда Тейлора.
 *
 * Для каждого члена ряда создаётся отдельный дочерний процесс (fork).
 * Дочерний процесс:
 *   - считает k-й член ряда;
 *   - печатает свой PID и рассчитанное значение;
 *   - записывает член ряда во временный файл;
 *   - завершается.
 *
 * Родительский процесс:
 *   - ждёт завершения всех дочерних процессов;
 *   - читает члены ряда из временных файлов;
 *   - суммирует их и возвращает результат.
 *
 * i, N, n — параметры точки и ряда.
 * y_value — указатель для записи результата.
 *
 * Возвращает 0 при успехе, -1 при ошибке.
 */
static int compute_y_processes(int i, int N, int n, double *y_value)
{
    double x = 2.0 * M_PI * (double)i / (double)N;

    /*
     * Массив PID дочерних процессов нужен, чтобы дождаться именно
     * тех процессов, которые были запущены для текущего y[i].
     */
    pid_t *pids = (pid_t *)malloc((size_t)n * sizeof(pid_t));
    if (pids == NULL)
    {
        fprintf(stderr, "Ошибка: недостаточно памяти для массива PID.\n");
        return -1;
    }

    /* 1) Запускаем отдельный процесс на каждый член ряда Тейлора. */
    for (int k = 0; k < n; ++k)
    {
        pid_t pid = fork();

        if (pid < 0)
        {
            /* fork() вернул ошибку — дочерний процесс не создан. */
            fprintf(stderr, "Ошибка fork() для i=%d, k=%d: %s\n",
                    i, k, strerror(errno));
            pids[k] = -1;
            continue;
        }

        if (pid == 0)
        {
            /*
             * ВЕТКА ДОЧЕРНЕГО ПРОЦЕССА.
             *
             * Здесь выполняется только один k-й член ряда.
             * Важно: после завершения работы дочерний процесс обязан
             * вызвать _exit(), чтобы не продолжить выполнение кода родителя.
             */
            double term = taylor_term(x, k);

            /* Выводим PID процесса и рассчитанное значение члена ряда. */
            printf("[Процесс] PID=%ld, i=%d, k=%d, член ряда = %.16f\n",
                   (long)getpid(), i, k, term);
            fflush(stdout); /* гарантируем немедленный вывод */

            char filename[256];
            make_term_filename(filename, sizeof(filename), i, k);

            if (write_term_to_file(filename, term) != 0)
            {
                _exit(1); /* завершаем дочерний процесс с кодом ошибки */
            }

            _exit(0); /* успешное завершение дочернего процесса */
        }

        /*
         * ВЕТКА РОДИТЕЛЬСКОГО ПРОЦЕССА.
         * fork() вернул PID созданного ребёнка — сохраняем его.
         */
        pids[k] = pid;
    }

    /* 2) Ожидаем завершения всех дочерних процессов. */
    for (int k = 0; k < n; ++k)
    {
        if (pids[k] <= 0)
        {
            continue; /* этот процесс не был успешно создан */
        }

        int status = 0;
        if (waitpid(pids[k], &status, 0) == -1)
        {
            fprintf(stderr, "Ошибка waitpid() для PID=%ld: %s\n",
                    (long)pids[k], strerror(errno));
        }
    }

    /* 3) Суммируем члены ряда, прочитанные из временных файлов. */
    double sum = 0.0;
    for (int k = 0; k < n; ++k)
    {
        char filename[256];
        make_term_filename(filename, sizeof(filename), i, k);

        double term = 0.0;
        if (read_term_from_file(filename, &term) == 0)
        {
            sum += term;
            remove_term_file(filename); /* временный файл больше не нужен */
        }
        else
        {
            /* Если файл не прочитан, всё равно пробуем удалить его. */
            remove_term_file(filename);
            free(pids);
            return -1;
        }
    }

    free(pids);
    *y_value = sum;
    return 0;
}

int main(int argc, char *argv[])
{
    /* Проверяем аргументы командной строки. */
    if (argc < 3 || argc > 4)
    {
        print_usage(argv[0]);
        return 1;
    }

    /* Считываем параметры N и n. */
    int N = atoi(argv[1]); /* количество точек массива y[i] */
    int n = atoi(argv[2]); /* количество членов ряда Тейлора */

    const char *output_filename =
        (argc == 4) ? argv[3] : DEFAULT_OUTPUT_FILE;

    /* Проверка корректности входных данных. */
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

    /* Открываем выходной файл для записи результатов y[i]. */
    FILE *output = fopen(output_filename, "w");
    if (output == NULL)
    {
        fprintf(stderr, "Ошибка: не удалось открыть файл '%s': %s\n",
                output_filename, strerror(errno));
        return 1;
    }

    printf("Вычисление y[i] = sin(2*PI*i/N), i=0..%d, N=%d, членов ряда n=%d\n",
           N - 1, N, n);
    printf("Результат будет записан в файл: %s\n\n", output_filename);

    /* Заголовок в выходном файле. */
    fprintf(output, "# y[i] = sin(2*PI*i/%d), i=0..%d, членов ряда n=%d\n", N, N - 1, n);
    fprintf(output, "# i\t x\t\t y[i] (ряд Тейлора)\t sin(x) (проверка)\n");

    /*
     * Основной цикл: для каждого i вычисляем y[i].
     * Головной процесс управляет вычислением и записывает итог в файл.
     */
    for (int i = 0; i < N; ++i)
    {
        double x = 2.0 * M_PI * (double)i / (double)N;
        double y_value = 0.0;

        printf("=== Вычисление y[%d], x = 2*PI*%d/%d = %.10f ===\n", i, i, N, x);

        if (compute_y_processes(i, N, n, &y_value) != 0)
        {
            fprintf(stderr, "Ошибка при вычислении y[%d].\n", i);
            fclose(output);
            return 1;
        }

        /* Головной процесс записывает полученное значение y[i] в файл. */
        fprintf(output, "%d\t%.10f\t%.16f\t%.16f\n",i, x, y_value, sin(x));
        fflush(output); /* сбрасываем буфер на диск */

        printf("Головной процесс PID=%ld: y[%d] = %.16f (проверка sin(x)=%.16f)\n\n",
               (long)getpid(), i, y_value, sin(x));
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