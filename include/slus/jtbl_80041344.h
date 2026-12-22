#ifndef SLUS_JTBL_80041344_H
#define SLUS_JTBL_80041344_H

#include "engine/graphics/image_commands.h"

#include "common.h"
#include "sdk/libgpu.h"

typedef struct {
    u16 cmd;
    u16 size;
    s32 offset;
    /* UNION: run_image_load_commands reads one payload as words (copy commands) or halfwords (palette, tile
     * and relocate commands), by command number. */
    union {
        struct { u16 x, y, w; } t;
        struct { s32 a, b; } m;
    } u;
} S_80041344;

extern u8 *decompress_lz(u8 *src, u8 *dst);
extern void *memcpy(void *dst, void *src, u32 size);

/* Process resource commands to upload images, copy data, and relocate pointers. */

#endif
