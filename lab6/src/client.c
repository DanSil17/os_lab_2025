#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>
#include <unistd.h>
#include <getopt.h>
#include <pthread.h>
#include <arpa/inet.h>

#include "common.h"

#define MAX_SERVERS 64

struct ServerTask {
    struct sockaddr_in address;
    uint64_t request[3];
    uint64_t result;
    int ok;
};

// Функция взаимодействия с сервером
void *RequestServer(void *arg) {
    struct ServerTask *task = arg;

    // Создаём сокет
    int fd = socket(AF_INET, SOCK_STREAM, 0);

    if (fd < 0) {
        perror("socket");
        return NULL;
    }

    // Подключаемся к серверу
    if (connect(fd,
                (struct sockaddr *)&task->address,
                sizeof(task->address)) < 0) {

        perror("connect");

    } else if (
        SendAll(fd, task->request,
                sizeof(task->request)) &&

        RecvAll(fd, &task->result,
                sizeof(task->result))) {

        task->ok = 1;

    } else {
        fprintf(stderr, "Network exchange failed\n");
    }

    close(fd);

    return NULL;
}

int main(int argc, char **argv) {
    uint64_t k = 0;
    uint64_t mod = 0;

    int has_k = 0;

    const char *path = NULL;

    struct option options[] = {
        {"k", required_argument, NULL, 'k'},
        {"mod", required_argument, NULL, 'm'},
        {"servers", required_argument, NULL, 's'},
        {0, 0, 0, 0}
    };

    int c;

    // Получаем аргументы
    while ((c = getopt_long(argc, argv, "k:m:s:",
                            options, NULL)) != -1) {

        switch (c) {
            case 'k':
                if (!ParseUInt(optarg, &k))
                    return 1;

                has_k = 1;
                break;

            case 'm':
                if (!ParseUInt(optarg, &mod))
                    return 1;
                break;

            case 's':
                path = optarg;
                break;

            default:
                return 1;
        }
    }

    // Проверяем аргументы
    if (!has_k || mod == 0 || !path ||
        optind != argc) {

        fprintf(stderr,
                "Usage: %s --k 12 --mod 17 "
                "--servers servers.txt\n",
                argv[0]);

        return 1;
    }

    // Открываем файл со списком серверов
    FILE *file = fopen(path, "r");

    if (!file) {
        perror("fopen");
        return 1;
    }

    struct ServerTask tasks[MAX_SERVERS] = {0};
    pthread_t threads[MAX_SERVERS];

    int count = 0;

    char token[128];

    // Считываем адреса серверов
    while (fscanf(file, "%127s", token) == 1) {

        char *colon = strchr(token, ':');

        uint64_t port;

        if (count == MAX_SERVERS || !colon)
            goto bad_file;

        *colon = '\0';

        if (!ParseUInt(colon + 1, &port) ||
            port == 0 || port > 65535 ||

            inet_pton(AF_INET, token,
                      &tasks[count].address.sin_addr)
                      != 1) {

            goto bad_file;
        }

        tasks[count].address.sin_family = AF_INET;

        tasks[count].address.sin_port =
            htons((uint16_t)port);

        count++;
    }

    if (ferror(file) || count == 0)
        goto bad_file;

    fclose(file);

    int created = 0;

    // Распределяем вычисления между серверами
    for (int i = 0; i < count; i++) {

        SplitRange(1, k, i, count,
                   &tasks[i].request[0],
                   &tasks[i].request[1]);

        tasks[i].request[2] = mod;

        // Для каждого сервера создаём поток
        if (pthread_create(&threads[i], NULL,
                           RequestServer,
                           &tasks[i]) != 0) {

            fprintf(stderr, "pthread_create failed\n");

            break;
        }

        created++;
    }

    uint64_t answer = 1 % mod;

    int ok = created == count;

    // Ожидаем ответы серверов
    for (int i = 0; i < created; i++) {

        if (pthread_join(threads[i], NULL) != 0)
            return 1;

        if (!tasks[i].ok) {
            ok = 0;
            continue;
        }

        printf("Server %d: %" PRIu64 "\n",
               i + 1, tasks[i].result);

        answer = MultModulo(
            answer, tasks[i].result, mod
        );
    }

    if (!ok) {
        fprintf(stderr, "Not all servers completed\n");
        return 1;
    }

    // Выводим итоговый результат
    printf("Answer: %" PRIu64 "\n", answer);

    return 0;

bad_file:

    fclose(file);

    fprintf(stderr, "Invalid servers file\n");

    return 1;
}