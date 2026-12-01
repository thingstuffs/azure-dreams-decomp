#ifndef ENGINE_GRAPHICS_SPRITE_ATTACHMENTS_H
#define ENGINE_GRAPHICS_SPRITE_ATTACHMENTS_H

#include "common.h"

typedef struct SpriteAttachmentEntry {
    /* 0x0 */ u8 flags; /* Active entry and end-of-table flags. */
    /* 0x1 */ u8 pad1[5];
    /* 0x6 */ u16 id;
    /* 0x8 */ u8 pad2[4];
} SpriteAttachmentEntry;

#endif
