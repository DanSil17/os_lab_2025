#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <getopt.h>
#include <sys/time.h>

#include "utils.h"
#include "sum.h"

// Аргументы для каждого потока
struct SumArgs {
    int *array;
    int begin;
    int end;
    long long result;
};

// Функция, выполняемая потоком
void *ThreadSum(void *arg) {
    struct SumArgs *a = arg;

    a->result = Sum(a->array, a->begin, a->end);

    return NULL;
}

int main(int argc, char **argv) {
    int threads_num = 0;
    int seed = -1;
    int array_size = 0;

    struct option options[] = {
        {"threads_num", required_argument, NULL, 't'},
        {"seed", required_argument, NULL, 's'},
        {"array_size", required_argument, NULL, 'a'},
        {0, 0, 0, 0}
    };

    int c;

    // Получение аргументов
    while ((c = getopt_long(argc, argv, "t:s:a:",
                            options, NULL)) != -1) {
        switch (c) {
            case 't':
                threads_num = atoi(optarg);
                break;

            case 's':
                seed = atoi(optarg);
                break;

            case 'a':
                array_size = atoi(optarg);
                break;

            default:
                return 1;
        }
    }

    // Проверка аргументов
    if (threads_num <= 0 || array_size <= 0 ||
        seed < 0 || threads_num > array_size ||
        optind != argc) {

        fprintf(stderr, "Invalid arguments\n");

        return 1;
    }

    // Выделение памяти
    int *array =
        malloc((size_t)array_size * sizeof(int));

    pthread_t *threads =
        malloc((size_t)threads_num * sizeof(*threads));

    struct SumArgs *args =
        malloc((size_t)threads_num * sizeof(*args));

    if (!array || !threads || !args) {
        free(array);
        free(threads);
        free(args);

        return 1;
    }

    GenerateArray(array, array_size, seed);

    struct timeval start, finish;
    gettimeofday(&start, NULL);

    int created = 0;

    // Создание потоков
    for (int i = 0; i < threads_num; i++) {
        args[i].array = array;

        args[i].begin =
            (long long)i * array_size / threads_num;

        args[i].end =
            (long long)(i + 1) * array_size / threads_num;

        if (pthread_create(&threads[i], NULL,
                           ThreadSum, &args[i]) != 0) {

            fprintf(stderr, "pthread_create failed\n");

            break;
        }

        created++;
    }

    long long total_sum = 0;

    // Ожидание потоков и объединение результатов
    for (int i = 0; i < created; i++) {

        if (pthread_join(threads[i], NULL) != 0) {

            fprintf(stderr, "pthread_join failed\n");

            return 1;
        }

        total_sum += args[i].result;
    }

    gettimeofday(&finish, NULL);

    double elapsed =
        (finish.tv_sec - start.tv_sec) * 1000.0 +
        (finish.tv_usec - start.tv_usec) / 1000.0;

    // Вывод результата
    if (created == threads_num) {
        printf("Total: %lld\n", total_sum);
        printf("Elapsed time: %fms\n", elapsed);
    }

    free(array);
    free(threads);
    free(args);

    return created == threads_num ? 0 : 1;
}