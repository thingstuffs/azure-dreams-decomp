#ifndef SLUS_JTBL_80041344_H
#define SLUS_JTBL_80041344_H

#include "engine/graphics/image_commands.h"

#include "common.h"
#include "sdk/libgpu.h"
#include "sdk/memory.h"

/* One command of an image load list: the command number, the byte distance to the next command (0 ends the list)
 * and the offset of its data from the start of the resource. */
typedef struct ImageLoadCommand {
    u16 cmd;
    u16 size;
    s32 offset;
    /* UNION: run_image_load_commands reads one payload as words (copy commands) or halfwords (palette, tile
     * and relocate commands), by command number. */
    union {
        struct { u16 x, y, w; } t;
        struct { s32 a, b; } m;
    } u;
} ImageLoadCommand;

/* Process resource commands to upload images, copy data, and relocate pointers. */

#endif
