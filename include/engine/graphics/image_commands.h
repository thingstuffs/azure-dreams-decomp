#ifndef ENGINE_GRAPHICS_IMAGE_COMMANDS_H
#define ENGINE_GRAPHICS_IMAGE_COMMANDS_H

#include "common.h"
#include "engine/scene/command_words.h"
#include "sdk/libgpu_types.h"

/* CdImageCommand.type. A palette row is one or more palettes of 16 colours. */
enum ImageCommandType {
    IMAGE_PACKED = 1, /* an LZ-packed picture */
    IMAGE_PALETTES = 2,
    IMAGE_UNPACK = 3, /* LZ-packed data to an address */
    IMAGE_COPY = 4, /* data to an address */
    IMAGE_PICTURE = 5,
    IMAGE_PALETTES_NOT_KEPT = 6, /* as 2, with PALETTES_NOT_KEPT */
    IMAGE_PALETTES_BLEND_ALL = 7, /* as 6 (but run_image_load_commands stores 4, not PALETTES_NOT_KEPT), and every colour but the first gets the translucency bit */
    IMAGE_PALETTES_BLEND = 8, /* as 6, and every colour but the first of each palette gets the translucency bit */
    IMAGE_RELOCATE = 9, /* offsets in the resource become addresses */
};

typedef struct {
    u16 type;   /* enum ImageCommandType */
    u16 next;   /* byte distance to the next command; 0 ends the list */
    u32 source; /* offset of the data from the start of the resource */
} CdImageCommand;

/* CdImageCommand.next is the byte distance to the following command. */
enum ImageCommandLink {
    IMAGE_COMMAND_END = 0, /* End the command list after executing this command */
};

/* One command of an image stream: the common prefix and the arguments of its type. A resource file starts with its
 * command list; a picture with its palette has two commands, the picture first and then its palette row. */
typedef struct {
    CdImageCommand header;
    /* UNION: header.type selects the member. run_cd_image_commands reads `copy` for IMAGE_UNPACK and IMAGE_COPY,
     * run_image_load_commands `base_relative_copy` for the same two; both read `area` for IMAGE_PACKED and IMAGE_PICTURE
     * and `upload` for the palette rows. For IMAGE_RELOCATE both read the first halfword of `upload` as the number
     * of offsets that become addresses. With `base_relative_copy`, IMAGE_UNPACK writes at the offset, but IMAGE_COPY
     * writes size + offset bytes at image_load_data_base itself. */
    union {
        RECT area; /* where the picture goes in VRAM */
        struct {
            u16 clut_id; /* where the first palette goes in VRAM */
            u16 palette_count;
            u16 flags; /* PALETTES_* */
            u16 unk_06;
        } upload;
        struct {
            void *destination;
            u32 size;
        } copy;
        struct {
            s32 offset; /* IMAGE_UNPACK: destination from image_load_data_base; IMAGE_COPY: added to size to give the length */
            s32 size;
        } base_relative_copy;
    } args;
} CdImageStreamCommand;

typedef struct {
    u32 unk_00;
    /* UNION: the resource holds an offset from its start; IMAGE_RELOCATE puts the address of the data in its place.
     * run_image_load_commands stores it through address; run_cd_image_commands adds the start to offset where it stands. */
    union {
        u32 offset;
        u8 *address;
    } data;
} CdImageRelocation;

void run_cd_image_commands(CdReadCommand *read, u8 *load_done, s32 execute);

/* The fixed RAM buffer that receives an image resource, which starts with its command list. */
#define IMAGE_LOAD_BUFFER ((CdImageStreamCommand *)0x80020000)

/* The same RAM in the words that LoadImage and StoreImage take: a scene transition keeps a VRAM rectangle there. */
#define IMAGE_LOAD_WORDS ((u32 *)IMAGE_LOAD_BUFFER)

void run_image_load_commands(CdImageStreamCommand *commands, u32 *scratch);

/* The execute argument of run_cd_image_commands selects how to process the image stream. */
enum ImageCommandMode {
    IMAGE_QUEUE_READ = 0, /* Queue the CD read and a callback that sets the completion byte */
    IMAGE_EXECUTE_STREAM = 1, /* Interpret the loaded commands and upload or copy their data */
};

#endif
