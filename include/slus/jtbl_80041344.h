#ifndef SLUS_JTBL_80041344_H
#define SLUS_JTBL_80041344_H

#include "engine/graphics/image_commands.h"

/* Present C interface; historical filename and TU boundary remain inferred. */
#include "common.h"
#include "sdk/libgpu.h"

typedef struct {
    u16 cmd;
    u16 size;
    s32 offset;
    /* UNION: run_image_load_commands walks one list of image commands and reads the payload of each by the
     * command number it tests first: the two copy commands read it as two words (m.a, m.b), the palette,
     * tile and relocation commands read the same bytes as three halfwords (t.x, t.y, t.w), and the two image
     * commands pass its address as the upload rectangle. One function reads one payload slot of one command
     * type either way; halfword reads of a word member, or word reads of halfword members, have no plain
     * spelling. */
    union {
        struct { u16 x, y, w; } t;
        struct { s32 a, b; } m;
    } u;
} S_80041344;

extern u8 *decompress_lz(u8 *src, u8 *dst);
extern void func_8004068C(u8 *src, u8 *dst);
extern void upload_vram_row_and_cache(void *src, s32 x, s32 y, s32 flags); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
extern void *memcpy(void *dst, void *src, u32 size);

/* Process resource commands to upload images, copy data, and relocate pointers. */

#endif
