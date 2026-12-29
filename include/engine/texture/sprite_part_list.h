#ifndef ENGINE_TEXTURE_SPRITE_PART_LIST_H
#define ENGINE_TEXTURE_SPRITE_PART_LIST_H

#include "common.h"
#include "shared/animation_views.h"

/* Leading part-list fields of a sprite bundle: the list of words, the count of leading pointer words, then frame
 * entries up to listEnd. An entry of kind 2 points at a chain of part commands that ends at the command with flag
 * 0x80; the loaders mark the first command of a processed chain with flag 8. The list is passed to the chain stamper
 * after its pointers are adjusted to where it was loaded. */
/* UNION: the word of a frame group is an offset until relocate_sprite_metadata_pointers has moved it; then
 * set_sprite_group_frame reads the entry of the group that its caller asks for. */
typedef union SpriteFrameGroup {
    s32 offset;
    AnimationFrameEntry *entries;
} SpriteFrameGroup;

typedef struct SpritePartList {
    /* UNION: an offset until relocate_sprite_metadata_pointers has moved it; then that routine walks the groups. */
    union {
        s32 offset;
        SpriteFrameGroup *groups;
    } list; /* frame-group pointers, followed by the frame entries themselves */
    s32 group_count;
    /* UNION: an offset until relocate_sprite_metadata_pointers has moved it; then the end of its entry walk and of the one of
     * offset_sprite_part_chains. */
    union {
        s32 offset;
        AnimationFrameEntry *entry;
    } listEnd;
} SpritePartList;

/* The frame entries follow the last frame group. */
static inline AnimationFrameEntry *sprite_list_frame_entries(const SpritePartList *parts)
{
    return (AnimationFrameEntry *)(parts->list.groups + parts->group_count);
}

/* Number of colors in one four-bit sprite palette block. */
enum PaletteBlockSize {
    PALETTE_COLORS = 16, /* Colors of one 4-bit palette */
};

/* SpriteSheetImage.pixels holds four blocks arranged in two columns in VRAM. */
enum ImageBlockLayout {
    IMAGE_BLOCKS_PER_COLUMN = 2, /* Advance to the second column after the top and bottom blocks */
    IMAGE_BLOCK_WIDTH = 0x20, /* Move the second column right by one block width measured in 16-bit VRAM words */
    IMAGE_BLOCK_HEIGHT = 0x80, /* Move odd blocks down by one block height in VRAM rows */
    IMAGE_BLOCK_WORDS = 0x800, /* Advance the source pointer by one complete block of 32-bit words */
};

/* A sprite sheet as it is read from the disc (0x11 sectors): four blocks of 32 by 128 halfwords, then sixteen palettes.
 * upload_image_tiles sends both to the video memory. */
typedef struct SpriteSheetImage {
    /* 0x0000 */ u32 pixels[4 * IMAGE_BLOCK_WORDS];
    /* 0x8000 */ u16 palettes[16][PALETTE_COLORS];
    /* 0x8200 */ u8 pad_8200[0x600];
} SpriteSheetImage;

/* Header of a loaded sprite bundle (the resources of indexed_sprite_bundle_records, the input buffer of the resource
 * queue). relocate_sprite_metadata_pointers moves the part list, its end, the words at +0x0C, +0x14 and +0x1C and
 * the pointer words of the list by the distance from anchor. Before that, +0x1C is the byte offset of the row that
 * load_indexed_sprite_bundle uploads twice, to the palette rows at y 488 and 486. */
typedef struct SpriteBundle {
    /* 0x00 */ SpritePartList parts;
    /* 0x0C */ u8 *image_data;
    /* 0x10 */ s32 unk_10;
    /* 0x14 */ s32 word_14;
    /* 0x18 */ s32 unk_18;
    /* 0x1C */ s32 palette_offset;
    /* 0x20 */ s32 width_blocks;
    /* 0x24 */ struct SpriteBundle *anchor; /* the address the bundle's pointers are relative to */
} SpriteBundle;

#endif
