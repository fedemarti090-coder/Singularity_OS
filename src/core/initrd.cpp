#include "initrd.hpp"
#include "multiboot.hpp"
#include "memory.hpp"
#include "serial.hpp"

namespace
{

    constexpr size_t TAR_BLOCK_SIZE = 512u;
    constexpr size_t MAX_FILES = 64u;

    struct __attribute__((packed)) UstarHeader
    {
        char name[100];
        char mode[8];
        char uid[8];
        char gid[8];
        char size[12];
        char mtime[12];
        char chksum[8];
        char typeflag;
        char linkname[100];
        char magic[6];
        char version[2];
        char uname[32];
        char gname[32];
        char devmajor[8];
        char devminor[8];
        char prefix[155];
        char pad[12];
    };

    initrd::FileEntry g_files[MAX_FILES];
    size_t g_file_count = 0;
    bool g_mounted = false;

    size_t parse_octal(const char *str, size_t max_len)
    {
        size_t val = 0;
        for (size_t i = 0; i < max_len; ++i)
        {
            const char c = str[i];
            if (c == '\0' || c == ' ')
            {
                if (val != 0)
                    break;
                continue;
            }
            if (c < '0' || c > '7')
            {
                break;
            }
            val = (val << 3) + static_cast<size_t>(c - '0');
        }
        return val;
    }

    bool str_eq(const char *a, const char *b)
    {
        if (!a || !b)
            return false;
        while (*a && *b)
        {
            if (*a != *b)
                return false;
            ++a;
            ++b;
        }
        return *a == *b;
    }

    bool is_zero_block(const uint8_t *blk)
    {
        for (size_t i = 0; i < TAR_BLOCK_SIZE; ++i)
        {
            if (blk[i] != 0)
                return false;
        }
        return true;
    }

    void copy_name(char *dst, const char *src, size_t max_len)
    {
        size_t i = 0;

        if (src[0] == '.' && src[1] == '/')
        {
            src += 2;
        }
        while (i + 1 < max_len && src[i] != '\0')
        {
            dst[i] = src[i];
            ++i;
        }
        dst[i] = '\0';
    }

} 

namespace initrd
{

    bool init(uint32_t mb_addr)
    {
        g_file_count = 0;
        g_mounted = false;
        memset(g_files, 0, sizeof(g_files));

        const auto *mb = reinterpret_cast<const multiboot::Info *>(mb_addr);
        if (!mb || (mb->flags & multiboot::INFO_MODS) == 0 || mb->mods_count == 0 || mb->mods_addr == 0)
        {
            Serial::write_line("[INITRD] No Multiboot module found");
            return false;
        }

        const auto *mods = reinterpret_cast<const multiboot::Module *>(mb->mods_addr);
        const uint32_t start = mods[0].mod_start;
        const uint32_t end = mods[0].mod_end;

        if (end <= start || (end - start) < TAR_BLOCK_SIZE)
        {
            Serial::write_line("[INITRD] Invalid module range");
            return false;
        }

        const uint8_t *base = reinterpret_cast<const uint8_t *>(start);
        const size_t total_len = static_cast<size_t>(end - start);
        size_t offset = 0;

        while (offset + TAR_BLOCK_SIZE <= total_len && g_file_count < MAX_FILES)
        {
            const uint8_t *blk = base + offset;
            if (is_zero_block(blk))
            {
                offset += TAR_BLOCK_SIZE;
                continue;
            }

            const auto *hdr = reinterpret_cast<const UstarHeader *>(blk);
            const size_t file_size = parse_octal(hdr->size, sizeof(hdr->size));
            const size_t data_offset = offset + TAR_BLOCK_SIZE;
            if (data_offset > total_len)
            {
                break;
            }
            const size_t avail = total_len - data_offset;
            const size_t clamped_size = (file_size > avail) ? avail : file_size;

            if (hdr->typeflag == '0' || hdr->typeflag == '\0')
            {
                FileEntry &entry = g_files[g_file_count++];
                copy_name(entry.name, hdr->name, sizeof(entry.name));
                entry.data = base + data_offset;
                entry.size = clamped_size;
            }

            const size_t padded = ((file_size + TAR_BLOCK_SIZE - 1u) / TAR_BLOCK_SIZE) * TAR_BLOCK_SIZE;
            offset = data_offset + padded;
        }

        g_mounted = true;
        Serial::write("[INITRD] Mounted USTAR archive | Files: ");
        Serial::write_dec(static_cast<uint32_t>(g_file_count));
        Serial::putc('\n');
        return true;
    }

    bool mounted()
    {
        return g_mounted;
    }

    size_t file_count()
    {
        return g_file_count;
    }

    bool get_file(size_t index, FileEntry &out)
    {
        if (!g_mounted || index >= g_file_count)
        {
            return false;
        }
        out = g_files[index];
        return true;
    }

    const uint8_t *find_file(const char *path, size_t *out_size)
    {
        if (!g_mounted || !path)
        {
            return nullptr;
        }
        if (path[0] == '.' && path[1] == '/')
        {
            path += 2;
        }

        for (size_t i = 0; i < g_file_count; ++i)
        {
            if (str_eq(g_files[i].name, path))
            {
                if (out_size)
                {
                    *out_size = g_files[i].size;
                }
                return g_files[i].data;
            }
        }
        return nullptr;
    }

}