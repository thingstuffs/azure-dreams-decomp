#ifndef ENGINE_TEXTURE_FRAME_SELECTION_H
#define ENGINE_TEXTURE_FRAME_SELECTION_H

#include "engine/texture/sprite_part_list.h"
#include "shared/animation_views.h"

/* SpriteFrameState fields used by both frame selectors. Here the resource
 * word at +0x28 addresses the loaded bundle's pointer slot. */
typedef struct S_800489F4_Obj {
    /* 0x00 */ AnimationFrameEntry *frame_entry;
    /* 0x04 */ s8 frame_index;
    /* 0x05 */ u8 pad05[3];
    /* 0x08 */ void *source;
    /* 0x0C */ u8 pad0C[8];
    /* 0x14 */ u16 flags;
    /* 0x16 */ u8 pad16[0x28 - 0x16];
    /* 0x28 */ SpriteBundle **resource;
} SpriteFrameSelection;

#endif
