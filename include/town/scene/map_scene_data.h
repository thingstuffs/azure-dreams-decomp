#ifndef TOWN_SCENE_MAP_SCENE_DATA_H
#define TOWN_SCENE_MAP_SCENE_DATA_H

#include "common.h"
#include "town/scene/position_entry.h"
#include "sdk/libgpu_types.h"

extern char town_map_blend_position_trace_format[8];
extern ScenePositionEntry town_map_theater_build_response_entries[2];
extern u8 town_map_theater_build_repeat_response[16];

/* Each placed callback supplies its own source array and rectangle. */
void blit_nonzero_u16_rectangle(u16 *source, RECT *rect);
extern u16 D_8001F2DC[];
extern RECT D_8001F2F4;

#endif
