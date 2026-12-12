#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <unistd.h>
#include <getopt.h>
#include <pthread.h>
#include <arpa/inet.h>

#include "common.h"

#define MAX_THREADS 128

struct FactorialArgs {
    uint64_t begin;
    uint64_t end;
    uint64_t mod;
    uint64_t result;
};

// Вычисление произведения по модулю
uint64_t Factorial(const struct FactorialArgs *args) {
    uint64_t result = 1 % args->mod;

    if (args->begin > args->end)
        return result;

    for (uint64_t i = args->begin; ; i++) {
        result = MultModulo(result, i, args->mod);

        if (i == args->end)
            break;
    }

    return result;
}

// Функция потока
void *ThreadFactorial(void *arg) {
    struct FactorialArgs *task = arg;

    task->result = Factorial(task);

    return NULL;
}

// Параллельное вычисление
int Calculate(const uint64_t request[3],
              int tnum, uint64_t *total) {

    uint64_t begin = request[0];
    uint64_t end = request[1];
    uint64_t mod = request[2];

    if (begin == 0 || mod == 0)
        return 0;

    uint64_t count =
        begin <= end ? end - begin + 1 : 0;

    pthread_t threads[MAX_THREADS];
    struct FactorialArgs tasks[MAX_THREADS];

    int created = 0;

    // Создаём потоки
    for (int i = 0; i < tnum; i++) {

        SplitRange(begin, count, i, tnum,
                   &tasks[i].begin, &tasks[i].end);

        tasks[i].mod = mod;

        if (pthread_create(&threads[i], NULL,
                           ThreadFactorial,
                           &tasks[i]) != 0)
            break;

        created++;
    }

    *total = 1 % mod;

    // Ожидаем потоки и объединяем результаты
    for (int i = 0; i < created; i++) {

        if (pthread_join(threads[i], NULL) != 0)
            _exit(1);

        *total = MultModulo(
            *total, tasks[i].result, mod
        );
    }

    return created == tnum;
}

int main(int argc, char **argv) {
    uint64_t port = 0;
    uint64_t tnum = 0;

    struct option options[] = {
        {"port", required_argument, NULL, 'p'},
        {"tnum", required_argument, NULL, 't'},
        {0, 0, 0, 0}
    };

    int c;

    // Получаем аргументы
    while ((c = getopt_long(argc, argv, "p:t:",
                            options, NULL)) != -1) {

        switch (c) {
            case 'p':
                if (!ParseUInt(optarg, &port))
                    return 1;
                break;

            case 't':
                if (!ParseUInt(optarg, &tnum))
                    return 1;
                break;

            default:
                return 1;
        }
    }

    // Проверяем аргументы
    if (port == 0 || port > 65535 ||
        tnum == 0 || tnum > MAX_THREADS ||
        optind != argc) {

        fprintf(stderr,
                "Usage: %s --port 20001 --tnum 4\n",
                argv[0]);

        return 1;
    }

    // Создаём TCP-сокет
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0) {
        perror("socket");
        return 1;
    }

    int reuse = 1;

    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
               &reuse, sizeof(reuse));

    // Настраиваем адрес сервера
    struct sockaddr_in address = {0};

    address.sin_family = AF_INET;
    address.sin_port = htons((uint16_t)port);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    // Привязываем сокет и начинаем прослушивание
    if (bind(server_fd,
             (struct sockaddr *)&address,
             sizeof(address)) < 0 ||
        listen(server_fd, 16) < 0) {

        perror("bind/listen");

        close(server_fd);

        return 1;
    }

    printf("Server listening at %" PRIu64 "\n", port);

    fflush(stdout);

    // Основной цикл сервера
    while (1) {

        // Ожидаем подключения клиента
        int client_fd = accept(server_fd, NULL, NULL);

        if (client_fd < 0) {
            perror("accept");
            continue;
        }

        uint64_t request[3];
        uint64_t total;

        // Получаем задание
        if (RecvAll(client_fd, request,
                    sizeof(request))) {

            printf("Receive: %" PRIu64
                   " %" PRIu64
                   " %" PRIu64 "\n",
                   request[0],
                   request[1],
                   request[2]);

            // Выполняем вычисления
            if (Calculate(request, (int)tnum, &total)) {

                printf("Total: %" PRIu64 "\n", total);

                // Отправляем результат
                if (!SendAll(client_fd, &total,
                             sizeof(total))) {
                    fprintf(stderr, "Send failed\n");
                }

            } else {
                fprintf(stderr, "Calculation failed\n");
            }

            fflush(stdout);
        }

        // Закрываем соединение с клиентом
        close(client_fd);
    }
}