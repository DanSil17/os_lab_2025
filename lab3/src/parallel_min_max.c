#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <limits.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <getopt.h>

#include "find_min_max.h"

int main(int argc, char **argv) {
    int seed = -1;
    int array_size = -1;
    int pnum = -1;
    bool with_files = false;

    // Аргументы командной строки
    struct option options[] = {
        {"seed", required_argument, NULL, 's'},
        {"array_size", required_argument, NULL, 'a'},
        {"pnum", required_argument, NULL, 'p'},
        {"by_files", no_argument, NULL, 'f'},
        {0, 0, 0, 0}
    };

    int c;

    while ((c = getopt_long(argc, argv, "s:a:p:f",
                            options, NULL)) != -1) {
        switch (c) {
            case 's': seed = atoi(optarg); break;
            case 'a': array_size = atoi(optarg); break;
            case 'p': pnum = atoi(optarg); break;
            case 'f': with_files = true; break;
            default: return 1;
        }
    }

    // Проверка аргументов
    if (seed <= 0 || array_size <= 0 ||
        pnum <= 0 || pnum > array_size ||
        optind != argc) {
        fprintf(stderr, "Invalid arguments\n");
        return 1;
    }

    // Создание массива и дескрипторов каналов
    int *array = malloc((size_t)array_size * sizeof(int));

    int (*fds)[2] = malloc((size_t)pnum * sizeof(*fds));

    if (!array || !fds) {
        free(array);
        free(fds);
        return 1;
    }

    GenerateArray(array, array_size, seed);

    int parent_pid = (int)getpid();

    struct timeval start, finish;
    gettimeofday(&start, NULL);

    // Создание дочерних процессов
    for (int i = 0; i < pnum; i++) {
        int begin = (long long)i * array_size / pnum;
        int end = (long long)(i + 1) * array_size / pnum;

        // Создаём канал до fork
        if (!with_files && pipe(fds[i]) == -1) {
            perror("pipe");
            return 1;
        }

        pid_t pid = fork();

        if (pid < 0) {
            perror("fork");
            return 1;
        }

        // Дочерний процесс
        if (pid == 0) {
            struct MinMax local = GetMinMax(array, begin, end);

            if (with_files) {
                char name[64];

                snprintf(name, sizeof(name),
                         "result_%d_%d.txt", parent_pid, i);

                FILE *file = fopen(name, "w");

                if (!file) {
                    _exit(1);
                }

                int written = fprintf(file, "%d %d\n",
                                      local.min, local.max);

                if (fclose(file) != 0 || written < 0) {
                    _exit(1);
                }

            } else {
                // Закрываем ненужные концы для чтения
                for (int j = 0; j <= i; j++) {
                    close(fds[j][0]);
                }

                if (write(fds[i][1], &local, sizeof(local))
                    != sizeof(local)) {
                    _exit(1);
                }

                close(fds[i][1]);
            }

            _exit(0);
        }

        // Родительский процесс не записывает в канал
        if (!with_files) {
            close(fds[i][1]);
        }
    }

    // Ожидаем завершения всех дочерних процессов
    int failed = 0;

    for (int i = 0; i < pnum; i++) {
        int status;

        if (wait(&status) == -1 ||
            !WIFEXITED(status) ||
            WEXITSTATUS(status) != 0) {
            failed = 1;
        }
    }

    if (failed) {
        fprintf(stderr, "Child process failed\n");
        return 1;
    }

    // Итоговые минимум и максимум
    struct MinMax result = {INT_MAX, INT_MIN};

    for (int i = 0; i < pnum; i++) {
        struct MinMax local;

        if (with_files) {
            char name[64];

            snprintf(name, sizeof(name),
                     "result_%d_%d.txt", parent_pid, i);

            FILE *file = fopen(name, "r");

            if (!file) {
                return 1;
            }

            int count = fscanf(file, "%d %d",
                               &local.min, &local.max);

            fclose(file);
            remove(name);

            if (count != 2) {
                return 1;
            }

        } else {
            ssize_t count = read(fds[i][0], &local,
                                 sizeof(local));

            close(fds[i][0]);

            if (count != sizeof(local)) {
                return 1;
            }
        }

        if (local.min < result.min) {
            result.min = local.min;
        }

        if (local.max > result.max) {
            result.max = local.max;
        }
    }

    // Измерение времени
    gettimeofday(&finish, NULL);

    double elapsed =
        (finish.tv_sec - start.tv_sec) * 1000.0 +
        (finish.tv_usec - start.tv_usec) / 1000.0;

    printf("Min: %d\n", result.min);
    printf("Max: %d\n", result.max);
    printf("Elapsed time: %fms\n", elapsed);

    free(array);
    free(fds);

    return 0;
}