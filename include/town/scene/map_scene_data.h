#ifndef TOWN_SCENE_MAP_SCENE_DATA_H
#define TOWN_SCENE_MAP_SCENE_DATA_H

#include "common.h"
#include "town/scene/position_entry.h"
#include "shared/vector.h"

extern char town_map_blend_position_trace_format[8];
extern ScenePositionEntry town_map_theater_build_response_entries[2];
extern u8 town_map_theater_build_repeat_response[16];

/* Each placed callback supplies its own source array and rectangle. */
typedef struct TownBlitRect {
    SignedPair16 origin;
    s16 width;
    s16 height;
} TownBlitRect;

void blit_nonzero_u16_rectangle(u16 *source, TownBlitRect *rect);
extern u16 D_8001F2DC[];
extern TownBlitRect D_8001F2F4;

#endif
