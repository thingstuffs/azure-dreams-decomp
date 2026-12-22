#ifndef ENGINE_TEXTURE_SPRITE_PART_LIST_H
#define ENGINE_TEXTURE_SPRITE_PART_LIST_H

#include "common.h"
#include "shared/animation_views.h"

struct SpritePartCommand;

/* Eight-byte entry of a sprite bundle's part list (SpritePartList.list after its leading words): an entry
 * of kind 2 points at a chain of part commands that ends at the command with flag 0x80; the bundle loaders
 * mark a processed chain's first command with flag 8. */
typedef struct SpritePartListEntry {
    s16 unk_00;
    s16 kind;
    struct SpritePartCommand *parts;
} SpritePartListEntry;

/* Leading part-list fields of a sprite bundle: the list of words, the count of leading pointer words, then
 * eight-byte entries up to listEnd. It is passed to the chain stamper after its pointers are adjusted to
 * where it was loaded. */
typedef struct SpritePartList {
    AnimationFrameEntry **list; /* frame-group pointers, followed by the frame entries themselves */
    s32 index;
    SpritePartListEntry *listEnd;
} SpritePartList;

/* Header of a loaded sprite bundle (the resources of indexed_sprite_bundle_records, the input buffer of the
 * resource queue). relocate_sprite_metadata_pointers moves the part list, its end, the words at +0x0C, +0x14
 * and +0x1C and the pointer words of the list by the distance from anchor. Before that, +0x1C is the byte
 * offset of the row that load_indexed_sprite_bundle uploads into both VRAM cache slots. */
typedef struct SpriteBundle {
    /* 0x00 */ SpritePartList parts;
    /* 0x0C */ u8 *image_data;
    /* 0x10 */ s32 unk_10;
    /* 0x14 */ s32 word_14;
    /* 0x18 */ s32 unk_18;
    /* 0x1C */ s32 payload_offset;
    /* 0x20 */ s32 width_blocks;
    /* 0x24 */ void *anchor; /* the address the bundle's pointers are relative to */
} SpriteBundle;

#endif
