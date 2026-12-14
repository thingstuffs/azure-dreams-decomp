#ifndef ENGINE_GRAPHICS_IMAGE_COMMANDS_H
#define ENGINE_GRAPHICS_IMAGE_COMMANDS_H

#include "common.h"

typedef struct {
    u16 type;
    u16 next;
    u32 source;
} CdImageCommand;

typedef struct {
    CdImageCommand header;
    /* LoadImage reads a rectangle here. Row uploads reuse its first three halfwords. */
    u16 x;
    u16 y;
    s16 flags;
    u16 height;
} CdImageUploadCommand;

/* Copy and decompression commands place a destination after the common
 * command prefix. Only the copy command reads the byte count. */
typedef struct {
    CdImageCommand header;
    void *destination;
    u32 size;
} CdImageCopyCommand;

typedef struct {
    u32 unk_00;
    u32 address;
} CdImageRelocation;

void run_cd_image_commands(u32 *stream_ref, u8 *state, s32 execute);

void run_image_load_commands(s32 data_base, void *scratch);

#endif
