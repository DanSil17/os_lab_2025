#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <getopt.h>

struct Task {
    long long begin;
    long long end;
};

int mod;
long long result;

pthread_mutex_t mut = PTHREAD_MUTEX_INITIALIZER;

// Функция потока
void *FactorialPart(void *arg) {
    struct Task *task = arg;

    long long local = 1 % mod;

    // Локальное произведение
    for (long long i = task->begin; i < task->end; i++) {
        local = (local * i) % mod;
    }

    // Критическая секция
    pthread_mutex_lock(&mut);

    result = (result * local) % mod;

    pthread_mutex_unlock(&mut);

    return NULL;
}

int main(int argc, char **argv) {
    int k = -1;
    int pnum = 0;

    struct option options[] = {
        {"k", required_argument, NULL, 'k'},
        {"pnum", required_argument, NULL, 'p'},
        {"mod", required_argument, NULL, 'm'},
        {0, 0, 0, 0}
    };

    int c;

    while ((c = getopt_long(argc, argv, "k:p:m:",
                            options, NULL)) != -1) {
        switch (c) {
            case 'k':
                k = atoi(optarg);
                break;

            case 'p':
                pnum = atoi(optarg);
                break;

            case 'm':
                mod = atoi(optarg);
                break;

            default:
                return 1;
        }
    }

    if (k < 0 || pnum <= 0 ||
        mod <= 0 || optind != argc) {
        fprintf(stderr, "Invalid arguments\n");
        return 1;
    }

    pthread_t *threads =
        malloc((size_t)pnum * sizeof(*threads));

    struct Task *tasks =
        malloc((size_t)pnum * sizeof(*tasks));

    if (!threads || !tasks) {
        free(threads);
        free(tasks);
        return 1;
    }

    result = 1 % mod;

    int created = 0;

    // Разделение вычислений и создание потоков
    for (int i = 0; i < pnum; i++) {
        tasks[i].begin =
            (long long)i * k / pnum + 1;

        tasks[i].end =
            (long long)(i + 1) * k / pnum + 1;

        if (pthread_create(&threads[i], NULL,
                           FactorialPart, &tasks[i]) != 0) {
            fprintf(stderr, "pthread_create failed\n");
            break;
        }

        created++;
    }

    // Ожидание потоков
    for (int i = 0; i < created; i++) {
        if (pthread_join(threads[i], NULL) != 0) {
            fprintf(stderr, "pthread_join failed\n");
            return 1;
        }
    }

    if (created == pnum) {
        printf("Result: %lld\n", result);
    }

    pthread_mutex_destroy(&mut);

    free(threads);
    free(tasks);

    return created == pnum ? 0 : 1;
}