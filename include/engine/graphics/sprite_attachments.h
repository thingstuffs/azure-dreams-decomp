#ifndef ENGINE_GRAPHICS_SPRITE_ATTACHMENTS_H
#define ENGINE_GRAPHICS_SPRITE_ATTACHMENTS_H

#include "common.h"

typedef struct SpriteAttachmentEntry {
    /* 0x0 */ u8 flags; /* Active entry and end-of-table flags; 1 / 2 mirror the offset in x / y against the sprite's flags. */
    /* 0x1 */ u8 pad1;
    /* 0x2 */ s8 offset_x; /* attachment point relative to the sprite origin (transform_sprite_attachment_point) */
    /* 0x3 */ s8 offset_y;
    /* 0x4 */ u8 pad4[2];
    /* 0x6 */ u16 id;
    /* 0x8 */ u8 pad2[4];
} SpriteAttachmentEntry;

#endif
