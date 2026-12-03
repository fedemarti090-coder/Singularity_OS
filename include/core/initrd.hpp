#pragma once

#include <stddef.h>
#include <stdint.h>

namespace initrd
{

    struct FileEntry
    {
        char name[100];
        const uint8_t *data;
        size_t size;
    };

    bool init(uint32_t mb_addr);
    bool mounted();

    size_t file_count();
    bool get_file(size_t index, FileEntry &out);
    const uint8_t *find_file(const char *path, size_t *out_size = nullptr);

}