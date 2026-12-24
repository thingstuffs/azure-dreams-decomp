#ifndef ENGINE_GRAPHICS_IMAGE_COMMANDS_H
#define ENGINE_GRAPHICS_IMAGE_COMMANDS_H

#include "common.h"

typedef struct {
    u16 type;
    u16 next;
    u32 source;
} CdImageCommand;

/* One command of an image stream: the common prefix and the arguments of its type. */
typedef struct {
    CdImageCommand header;
    /* UNION: header.type selects the arm: run_cd_image_commands reads `copy` for types 3 and 4 and `upload` for the others. */
    union {
        struct {
            /* LoadImage reads a rectangle here. Row uploads reuse its first three halfwords. */
            u16 x;
            u16 y;
            s16 flags;
            u16 height;
        } upload;
        struct {
            void *destination;
            u32 size;
        } copy;
    } args;
} CdImageStreamCommand;

typedef struct {
    u32 unk_00;
    u32 address;
} CdImageRelocation;

void run_cd_image_commands(u32 *stream_ref, u8 *state, s32 execute);

/* The fixed RAM buffer that receives an image resource, which starts with its command list. */
#define IMAGE_LOAD_BUFFER ((u8 *)0x80020000)

void run_image_load_commands(u8 *data_base, void *scratch);

#endif
