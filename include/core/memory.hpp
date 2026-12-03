#pragma once

#include <stddef.h>
#include <stdint.h>

extern "C"
{
    void *memcpy(void *dst, const void *src, size_t n);
    void *memset(void *dst, int val, size_t n);
    void *memmove(void *dst, const void *src, size_t n);
    int memcmp(const void *a, const void *b, size_t n);
}

namespace mem
{
    size_t strlen(const char *s);
    int strcmp(const char *a, const char *b);
    int strncmp(const char *a, const char *b, size_t n);
}