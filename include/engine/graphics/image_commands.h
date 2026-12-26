#ifndef ENGINE_GRAPHICS_IMAGE_COMMANDS_H
#define ENGINE_GRAPHICS_IMAGE_COMMANDS_H

#include "common.h"

/* CdImageCommand.type. A palette row is one or more palettes of 16 colours. */
enum ImageCommandType {
    IMAGE_PACKED = 1, /* an LZ-packed picture */
    IMAGE_PALETTES = 2,
    IMAGE_UNPACK = 3, /* LZ-packed data to an address */
    IMAGE_COPY = 4, /* data to an address */
    IMAGE_PICTURE = 5,
    IMAGE_PALETTES_NOT_KEPT = 6, /* as 2, with PALETTES_NOT_KEPT */
    IMAGE_PALETTES_BLEND_ALL = 7, /* as 6, and every colour but the first gets the translucency bit */
    IMAGE_PALETTES_BLEND = 8, /* the same, but the first of each palette stays */
    IMAGE_RELOCATE = 9, /* offsets in the resource become addresses */
};

typedef struct {
    u16 type;   /* enum ImageCommandType */
    u16 next;   /* byte distance to the next command; 0 ends the list */
    u32 source; /* offset of the data from the start of the resource */
} CdImageCommand;

/* One command of an image stream: the common prefix and the arguments of its type. A resource file starts with its
 * command list; a picture with its palette has two commands, the picture first and then its palette row. */
typedef struct {
    CdImageCommand header;
    /* UNION: header.type selects the member. run_cd_image_commands reads `copy` for IMAGE_UNPACK and IMAGE_COPY,
     * run_image_load_commands `copy_at_offset` for the same two; both read `upload` for the others. */
    union {
        struct {
            /* LoadImage reads a rectangle here. Row uploads reuse its first three halfwords. */
            u16 x;
            u16 y;
            u16 flags; /* for palettes: PALETTES_* */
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
