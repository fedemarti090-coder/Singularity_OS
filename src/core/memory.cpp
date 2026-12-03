#include "memory.hpp"

extern "C"
{

    void *memcpy(void *dst, const void *src, size_t n)
    {
        uint8_t *d = static_cast<uint8_t *>(dst);
        const uint8_t *s = static_cast<const uint8_t *>(src);

        // blocchi da 4 byte (quando possibili)
        if (((reinterpret_cast<uintptr_t>(d) | reinterpret_cast<uintptr_t>(s)) & 3u) == 0)
        {
            uint32_t *d32 = reinterpret_cast<uint32_t *>(d);
            const uint32_t *s32 = reinterpret_cast<const uint32_t *>(s);
            while (n >= 4)
            {
                *d32++ = *s32++;
                n -= 4;
            }
            d = reinterpret_cast<uint8_t *>(d32);
            s = reinterpret_cast<const uint8_t *>(s32);
        }

        while (n--)
        {
            *d++ = *s++;
        }

        return dst;
    }

    void *memset(void *dst, int val, size_t n)
    {
        uint8_t *d = static_cast<uint8_t *>(dst);
        const uint8_t byte_val = static_cast<uint8_t>(val);

        if ((reinterpret_cast<uintptr_t>(d) & 3u) == 0 && n >= 4)
        {
            const uint32_t pattern =
                static_cast<uint32_t>(byte_val) |
                (static_cast<uint32_t>(byte_val) << 8) |
                (static_cast<uint32_t>(byte_val) << 16) |
                (static_cast<uint32_t>(byte_val) << 24);
            uint32_t *d32 = reinterpret_cast<uint32_t *>(d);
            while (n >= 4)
            {
                *d32++ = pattern;
                n -= 4;
            }
            d = reinterpret_cast<uint8_t *>(d32);
        }

        while (n--)
        {
            *d++ = byte_val;
        }

        return dst;
    }

    void *memmove(void *dst, const void *src, size_t n)
    {
        uint8_t *d = static_cast<uint8_t *>(dst);
        const uint8_t *s = static_cast<const uint8_t *>(src);

        if (d == s || n == 0)
        {
            return dst;
        }

        if (d < s)
        {
            return memcpy(dst, src, n);
        }

        
        d += n;
        s += n;
        while (n--)
        {
            *--d = *--s;
        }

        return dst;
    }

    int memcmp(const void *a, const void *b, size_t n)
    {
        const uint8_t *p1 = static_cast<const uint8_t *>(a);
        const uint8_t *p2 = static_cast<const uint8_t *>(b);

        for (size_t i = 0; i < n; ++i)
        {
            if (p1[i] != p2[i])
            {
                return (p1[i] < p2[i]) ? -1 : 1;
            }
        }

        return 0;
    }

}

namespace mem
{

    size_t strlen(const char *s)
    {
        if (!s)
            return 0;
        size_t len = 0;
        while (s[len] != '\0')
        {
            ++len;
        }
        return len;
    }

    int strcmp(const char *a, const char *b)
    {
        if (a == b)
            return 0;
        if (!a)
            return -1;
        if (!b)
            return 1;

        while (*a && (*a == *b))
        {
            ++a;
            ++b;
        }

        return static_cast<int>(static_cast<uint8_t>(*a)) -
               static_cast<int>(static_cast<uint8_t>(*b));
    }

    int strncmp(const char *a, const char *b, size_t n)
    {
        if (n == 0 || a == b)
            return 0;
        if (!a)
            return -1;
        if (!b)
            return 1;

        for (size_t i = 0; i < n; ++i)
        {
            const uint8_t c1 = static_cast<uint8_t>(a[i]);
            const uint8_t c2 = static_cast<uint8_t>(b[i]);
            if (c1 != c2)
            {
                return (c1 < c2) ? -1 : 1;
            }
            if (c1 == '\0')
            {
                return 0;
            }
        }

        return 0;
    }

}