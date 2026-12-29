#ifndef TOWN_PLAYER_OVERLAY_HEIGHT_DATA_H
#define TOWN_PLAYER_OVERLAY_HEIGHT_DATA_H

#include "common.h"

enum {
    OVERLAY_OT_SLOT = 0x1F0,
    OVERLAY_BUFFER_HEIGHT = 224,
    MAP_VIEW_FULL_HEIGHT = 224, /* Height of the map's view on the whole screen */
    OVERLAY_PAGE_SIZE = 256,
    OVERLAY_HEIGHT_BIAS = 6,
    OVERLAY_MAX_HEIGHT = 63,
    OVERLAY_ORIGIN_X = 32,
    OVERLAY_ORIGIN_Y = 57
};

extern s32 overlay_height_in_range;

/* Signed 16-bit x and y select the page and base UVs. The source quad also uses x as u16. Its 16-bit extents set
 * its size and the byte UV limits. Only v3 casts height to u8 before adding it. */
typedef struct PlayerOverlayTextureRect {
    s16 x;
    s16 y;
    u16 width;
    u16 height;
} PlayerOverlayTextureRect;

extern PlayerOverlayTextureRect player_overlay_texture_rect;

#endif
