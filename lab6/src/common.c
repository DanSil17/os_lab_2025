#include "common.h"
#include <stdlib.h>
#include <errno.h>
#include <sys/socket.h>

// Преобразование строки в число
int ParseUInt(const char *text, uint64_t *value) {
    char *end;

    if (*text < '0' || *text > '9')
        return 0;

    errno = 0;

    unsigned long long number =
        strtoull(text, &end, 10);

    if (errno || *end != '\0')
        return 0;

    *value = number;

    return 1;
}

// Умножение по модулю
uint64_t MultModulo(uint64_t a, uint64_t b,
                    uint64_t mod) {
    return (uint64_t)(((__uint128_t)a * b) % mod);
}

// Разделение диапазона
void SplitRange(uint64_t start, uint64_t count,
                int i, int parts,
                uint64_t *begin, uint64_t *end) {

    uint64_t q = count / parts;
    uint64_t r = count % parts;

    uint64_t index = (uint64_t)i;

    uint64_t length = q + (index < r);

    uint64_t offset =
        index * q + (index < r ? index : r);

    if (length == 0) {
        *begin = 1;
        *end = 0;
        return;
    }

    *begin = start + offset;
    *end = *begin + (length - 1);
}

// Отправка всех данных
int SendAll(int fd, const void *data, size_t size) {
    const char *p = data;

    while (size > 0) {
        ssize_t n = send(fd, p, size, MSG_NOSIGNAL);

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0)
            return 0;

        p += n;
        size -= (size_t)n;
    }

    return 1;
}

// Получение всех данных
int RecvAll(int fd, void *data, size_t size) {
    char *p = data;

    while (size > 0) {
        ssize_t n = recv(fd, p, size, 0);

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0)
            return 0;

        p += n;
        size -= (size_t)n;
    }

    return 1;
}