#ifndef ENGINE_GRAPHICS_IMAGE_COMMANDS_H
#define ENGINE_GRAPHICS_IMAGE_COMMANDS_H

#include "common.h"

typedef struct {
    u16 type;
    u16 next;   /* byte distance to the next command; 0 ends the list */
    u32 source; /* offset of the data from the start of the resource */
} CdImageCommand;

/* One command of an image stream: the common prefix and the arguments of its type. A resource file starts with its
 * command list; a picture with its palette has two commands, the picture first and then its palette row. */
typedef struct {
    CdImageCommand header;
    /* UNION: header.type selects the member. run_cd_image_commands reads `copy` for types 3 and 4,
     * run_image_load_commands `copy_at_offset` for the same two; both read `upload` for the others. */
    union {
        struct {
            /* LoadImage reads a rectangle here. Row uploads reuse its first three halfwords. */
            u16 x;
            u16 y;
            u16 flags;
            u16 height;
        } upload;
        struct {
            void *destination;
            u32 size;
        } copy;
        struct {
            s32 offset; /* from image_load_data_base */
            s32 size;
        } copy_at_offset;
    } args;
} CdImageStreamCommand;

typedef struct {
    u32 unk_00;
    u32 address;
} CdImageRelocation;

void run_cd_image_commands(u32 *stream_ref, u8 *state, s32 execute);

/* The fixed RAM buffer that receives an image resource, which starts with its command list. */
#define IMAGE_LOAD_BUFFER ((u8 *)0x80020000)

/* The same RAM in the words that LoadImage and StoreImage take: a scene transition keeps a VRAM rectangle there. */
#define IMAGE_LOAD_WORDS ((u32 *)IMAGE_LOAD_BUFFER)

void run_image_load_commands(u8 *data_base, void *scratch);

#endif
