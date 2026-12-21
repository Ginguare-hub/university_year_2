#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Структура для накопления итогов обхода. */
typedef struct
{
    unsigned long long real_size;      /* суммарный реальный (логический) размер файлов, байт */
    unsigned long long allocated_size; /* суммарный размер, выделенный ОС на диске, байт */
    unsigned long long file_count;     /* количество просмотренных файлов */
} Totals;

/* Печатает подсказку по использованию программы. */
static void print_usage(const char *program_name)
{
    fprintf(stderr, "Использование: %s <каталог>\n", program_name);
}

/* Печатает сообщение об ошибке на основе errno. */
static void print_error(const char *prefix, const char *path)
{
    fprintf(stderr, "Ошибка: %s '%s': %s\n", prefix, path, strerror(errno));
}

/* Проверяет, является ли имя текущей или родительской директорией. */
static int is_dot_dir(const char *name)
{
    return strcmp(name, ".") == 0 || strcmp(name, "..") == 0;
}

/*
 * Формирует полный путь: parent + "/" + name.
 * Память выделяется динамически — вызывающий должен сделать free().
 */
static char *join_path(const char *parent, const char *name)
{
    size_t parent_len = strlen(parent);
    size_t name_len = strlen(name);
    int need_slash = (parent_len > 0 && parent[parent_len - 1] != '/');
    size_t total = parent_len + (need_slash ? 1 : 0) + name_len + 1;

    char *path = malloc(total);
    if (path == NULL)
    {
        fprintf(stderr, "Ошибка: недостаточно памяти.\n");
        return NULL;
    }

    if (need_slash)
    {
        snprintf(path, total, "%s/%s", parent, name);
    }
    else
    {
        snprintf(path, total, "%s%s", parent, name);
    }

    return path;
}

/*
 * Добавляет размеры одного обычного файла в итог.
 * Используется stat (по условию задания):
 *   st_size   — реальный размер файла в байтах;
 *   st_blocks — число выделенных блоков по 512 байт.
 */
static void process_file(const char *path, Totals *totals)
{
    struct stat sb;

    if (stat(path, &sb) != 0)
    {
        print_error("не удалось получить информацию о файле", path);
        return;
    }

    if (!S_ISREG(sb.st_mode))
    {
        return; /* считаем только обычные файлы */
    }

    totals->real_size += (unsigned long long)sb.st_size;
    totals->allocated_size += (unsigned long long)sb.st_blocks * 512ULL;
    totals->file_count++;
}

/* Рекурсивно обходит каталог и все его подкаталоги. */
static void scan_directory(const char *dir_path, Totals *totals)
{
    DIR *dir = opendir(dir_path);
    if (dir == NULL)
    {
        print_error("не удалось открыть каталог", dir_path);
        return;
    }

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL)
    {
        if (is_dot_dir(entry->d_name))
        {
            continue;
        }

        char *full_path = join_path(dir_path, entry->d_name);
        if (full_path == NULL)
        {
            continue;
        }

        struct stat sb;
        if (stat(full_path, &sb) != 0)
        {
            print_error("не удалось получить информацию", full_path);
            free(full_path);
            continue;
        }

        if (S_ISDIR(sb.st_mode))
        {
            /* Рекурсивный спуск в подкаталог. */
            scan_directory(full_path, totals);
        }
        else if (S_ISREG(sb.st_mode))
        {
            totals->real_size += (unsigned long long)sb.st_size;
            totals->allocated_size += (unsigned long long)sb.st_blocks * 512ULL;
            totals->file_count++;
        }

        free(full_path);
    }

    if (closedir(dir) != 0)
    {
        print_error("не удалось закрыть каталог", dir_path);
    }
}

/* Считает коэффициент использования дискового пространства в процентах. */
static double calculate_usage_percent(unsigned long long real_size,
                                      unsigned long long allocated_size)
{
    if (allocated_size == 0)
    {
        return 0.0;
    }
    return ((double)real_size / (double)allocated_size) * 100.0;
}

/* Выводит итоговый отчёт. */
static void print_report(const char *dir_path, const Totals *totals)
{
    double usage_percent = calculate_usage_percent(totals->real_size,
                                                   totals->allocated_size);

    printf("Каталог: %s\n", dir_path);
    printf("Число просмотренных файлов: %llu\n", totals->file_count);
    printf("Суммарный реальный размер файлов: %llu байт\n", totals->real_size);
    printf("Суммарный размер, выделенный ОС на диске: %llu байт\n",
           totals->allocated_size);
    printf("Коэффициент использования дискового пространства: %.2f %%\n",
           usage_percent);
}

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        print_usage(argv[0]);
        return 1;
    }

    const char *dir_path = argv[1];

    struct stat sb;
    if (stat(dir_path, &sb) != 0 || !S_ISDIR(sb.st_mode))
    {
        fprintf(stderr, "Ошибка: '%s' не существует или не является каталогом.\n",
                dir_path);
        return 1;
    }

    Totals totals = {0, 0, 0};
    scan_directory(dir_path, &totals);
    print_report(dir_path, &totals);

    return 0;
}