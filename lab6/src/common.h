#ifndef COMMON_H
#define COMMON_H

#include <stdint.h>
#include <stddef.h>

int ParseUInt(const char *text, uint64_t *value);

uint64_t MultModulo(uint64_t a, uint64_t b, uint64_t mod);

void SplitRange(uint64_t start, uint64_t count,
                int i, int parts,
                uint64_t *begin, uint64_t *end);

int SendAll(int fd, const void *data, size_t size);

int RecvAll(int fd, void *data, size_t size);

#endif