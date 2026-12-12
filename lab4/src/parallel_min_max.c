#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <limits.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <getopt.h>
#include <signal.h>
#include <errno.h>

#include "find_min_max.h"

// Обработка таймаута
static volatile sig_atomic_t timeout_expired = 0;

static void on_alarm(int sig) {
    (void)sig;
    timeout_expired = 1;
}

int main(int argc, char **argv) {
    int seed = -1;
    int array_size = -1;
    int pnum = -1;
    int timeout = 0;
    bool with_files = false;

    struct option options[] = {
        {"seed", required_argument, NULL, 's'},
        {"array_size", required_argument, NULL, 'a'},
        {"pnum", required_argument, NULL, 'p'},
        {"by_files", no_argument, NULL, 'f'},
        {"timeout", required_argument, NULL, 't'},
        {0, 0, 0, 0}
    };

    int c;

    while ((c = getopt_long(argc, argv, "s:a:p:ft:",
                            options, NULL)) != -1) {
        switch (c) {
            case 's':
                seed = atoi(optarg);
                break;

            case 'a':
                array_size = atoi(optarg);
                break;

            case 'p':
                pnum = atoi(optarg);
                break;

            case 'f':
                with_files = true;
                break;

            case 't':
                timeout = atoi(optarg);

                if (timeout <= 0)
                    return 1;

                break;

            default:
                return 1;
        }
    }

    if (seed <= 0 || array_size <= 0 ||
        pnum <= 0 || pnum > array_size ||
        optind != argc) {
        fprintf(stderr, "Invalid arguments\n");
        return 1;
    }

    // Выделение памяти
    int *array =
        malloc((size_t)array_size * sizeof(int));

    int (*fds)[2] =
        malloc((size_t)pnum * sizeof(*fds));

    pid_t *pids =
        malloc((size_t)pnum * sizeof(*pids));

    if (!array || !fds || !pids) {
        free(array);
        free(fds);
        free(pids);
        return 1;
    }

    GenerateArray(array, array_size, seed);

    int parent_pid = (int)getpid();

    struct timeval start, finish;
    gettimeofday(&start, NULL);

    // Устанавливаем обработчик и запускаем таймер
    if (timeout > 0) {
        if (signal(SIGALRM, on_alarm) == SIG_ERR) {
            perror("signal");

            free(array);
            free(fds);
            free(pids);

            return 1;
        }

        alarm((unsigned int)timeout);
    }

    int created = 0;
    int failed = 0;

    // Создание дочерних процессов
    for (int i = 0; i < pnum && !timeout_expired; i++) {

        int begin = (long long)i * array_size / pnum;
        int end = (long long)(i + 1) * array_size / pnum;

        if (!with_files && pipe(fds[i]) == -1) {
            perror("pipe");
            failed = 1;
            break;
        }

        pid_t pid = fork();

        if (pid < 0) {
            perror("fork");

            if (!with_files) {
                close(fds[i][0]);
                close(fds[i][1]);
            }

            failed = 1;
            break;
        }

        // Дочерний процесс
        if (pid == 0) {
            struct MinMax local =
                GetMinMax(array, begin, end);

            if (with_files) {
                char name[64];

                snprintf(name, sizeof(name),
                         "result_%d_%d.txt", parent_pid, i);

                FILE *file = fopen(name, "w");

                if (!file)
                    _exit(1);

                int written = fprintf(file, "%d %d\n",
                                      local.min, local.max);

                if (fclose(file) != 0 || written < 0)
                    _exit(1);

            } else {
                for (int j = 0; j <= i; j++)
                    close(fds[j][0]);

                if (write(fds[i][1], &local, sizeof(local))
                    != sizeof(local))
                    _exit(1);

                close(fds[i][1]);
            }

            _exit(0);
        }

        // Сохраняем PID дочернего процесса
        pids[i] = pid;
        created++;

        if (!with_files)
            close(fds[i][1]);
    }

    // Ожидание процессов с учётом таймаута
    int timed_out = 0;

    for (int i = 0; i < created; i++) {
        int status;
        pid_t waited;

        do {
            // Если время истекло, завершаем потомков
            if (timeout_expired && !timed_out) {
                timed_out = 1;

                for (int j = i; j < created; j++)
                    kill(pids[j], SIGKILL);
            }

            waited = waitpid(
                pids[i],
                &status,
                timeout > 0 && !timed_out ? WNOHANG : 0
            );

            if (waited == 0)
                usleep(1000);

        } while (waited == 0 ||
                 (waited == -1 && errno == EINTR));

        if (waited == -1 ||
            !WIFEXITED(status) ||
            WEXITSTATUS(status) != 0)
            failed = 1;
    }

    // Отключаем таймер
    alarm(0);

    if (created < pnum && timeout_expired)
        timed_out = 1;

    // Обработка ошибок и таймаута
    if (timed_out || failed || created != pnum) {

        for (int i = 0; i < created; i++) {
            if (with_files) {
                char name[64];

                snprintf(name, sizeof(name),
                         "result_%d_%d.txt", parent_pid, i);

                remove(name);

            } else {
                close(fds[i][0]);
            }
        }

        free(array);
        free(fds);
        free(pids);

        fprintf(stderr, "%s\n",
                timed_out
                ? "Timeout: child processes killed"
                : "Child process failed");

        return timed_out ? 124 : 1;
    }

    // Объединение результатов
    struct MinMax result = {INT_MAX, INT_MIN};

    for (int i = 0; i < pnum; i++) {
        struct MinMax local;

        if (with_files) {
            char name[64];

            snprintf(name, sizeof(name),
                     "result_%d_%d.txt", parent_pid, i);

            FILE *file = fopen(name, "r");

            if (!file)
                return 1;

            int count = fscanf(file, "%d %d",
                               &local.min, &local.max);

            fclose(file);
            remove(name);

            if (count != 2)
                return 1;

        } else {
            ssize_t count =
                read(fds[i][0], &local, sizeof(local));

            close(fds[i][0]);

            if (count != sizeof(local))
                return 1;
        }

        if (local.min < result.min)
            result.min = local.min;

        if (local.max > result.max)
            result.max = local.max;
    }

    // Вычисляем время выполнения
    gettimeofday(&finish, NULL);

    double elapsed =
        (finish.tv_sec - start.tv_sec) * 1000.0 +
        (finish.tv_usec - start.tv_usec) / 1000.0;

    printf("Min: %d\n", result.min);
    printf("Max: %d\n", result.max);
    printf("Elapsed time: %fms\n", elapsed);

    free(array);
    free(fds);
    free(pids);

    return 0;
}