#include "common.h"

#include "engine/graphics.h"

enum { LZ_LENGTH_MASK = 0xF };
enum { LZ_FLAG_BITS = 8 };

/* Decompress an LZ stream with LSB-first flags and return the end of the output. */
u8 *decompress_lz(u8 *src, void *output) {
    u8 *dst = output;
    u32 flags;
    s32 bits_left;
    u32 offset;
    s32 copy_count;
    u8 *copy_src;

    flags = 0;
    bits_left = 1;

    while (1) {
        if (--bits_left == 0) {
            flags = *src;
            src++;
            bits_left = LZ_FLAG_BITS;
        }
        if ((flags & 1) == 0) {
            flags = flags >> 1;
            *dst = *src;
            src++;
            dst++;
            continue;
        }

        bits_left--;
        flags = flags >> 1;
        if (bits_left == 0) {
            flags = *src;
            src++;
            bits_left = LZ_FLAG_BITS;
        }
        if ((flags & 1) == 0) {
            offset = (*src << 8) | src[1];
            flags = flags >> 1;
            if (offset == 0) {
                break;
            }
            copy_count = offset & LZ_LENGTH_MASK;
            src += 2;
            if (copy_count != 0) {
                copy_count += 2;
            } else {
                copy_count = *src + 1;
                src++;
            }
            offset = offset >> 4;

        } else {
            bits_left--;
            flags = flags >> 1;
            if (bits_left == 0) {
                flags = *src;
                src++;
                bits_left = LZ_FLAG_BITS;
                copy_count = (flags & 1) << 1;
            } else {
                copy_count = (flags & 1) << 1;
            }
            bits_left--;
            flags = flags >> 1;
            if (bits_left == 0) {
                flags = *src;
                src++;
                bits_left = LZ_FLAG_BITS;
            }
            copy_count += 2;
            copy_count += flags & 1;
            flags = flags >> 1;
            offset = *src;
            src++;
            if (offset == 0) {
                offset = 0x100;
            }
        }

        copy_src = dst - offset;
        if (copy_count == 0) {
            continue;
        }
        do {
            *dst = *copy_src;
            copy_src++;
            copy_count--;
            dst++;
        } while (copy_count != 0);
    }
    return dst;
}
