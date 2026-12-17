#ifndef TOWN_SCENE_MAP_DISPLAY_DATA_H
#define TOWN_SCENE_MAP_DISPLAY_DATA_H

#include "common.h"

typedef struct MapDisplayEntry {
    s32 map_index;
    u8 *text;
    s16 position_offset;
} MapDisplayEntry;

extern MapDisplayEntry map_display_entries[];

#endif
