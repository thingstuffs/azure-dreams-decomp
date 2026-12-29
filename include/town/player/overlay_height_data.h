#ifndef TOWN_PLAYER_OVERLAY_HEIGHT_DATA_H
#define TOWN_PLAYER_OVERLAY_HEIGHT_DATA_H

#include "common.h"

enum {
    OVERLAY_OT_SLOT = 0x1F0,
    OVERLAY_BUFFER_HEIGHT = 224,
    OVERLAY_PAGE_SIZE = 256,
    OVERLAY_HEIGHT_BIAS = 6,
    OVERLAY_MAX_HEIGHT = 63,
    OVERLAY_ORIGIN_X = 32,
    OVERLAY_ORIGIN_Y = 57
};

extern s32 overlay_height_in_range;

/* Texture rectangle used for the page selector and overlay UV limits.
 * Coordinates retain both signed and unsigned halfword reads; extents are
 * read as bytes for UVs and as halfwords for the projected rectangle. */
typedef struct PlayerOverlayTextureRect {
    s16 x;
    s16 y;
    u16 width;
    u16 height;
} PlayerOverlayTextureRect;

extern PlayerOverlayTextureRect player_overlay_texture_rect;

#endif
