#ifndef TOWN_SCENE_MAP_DISPLAY_DATA_H
#define TOWN_SCENE_MAP_DISPLAY_DATA_H

#include "common.h"

typedef struct MapDisplayEntry {
    s32 map_index;
    char *text;
    s16 position_offset;
} MapDisplayEntry;

extern MapDisplayEntry map_display_entries[];

/* Scene update callbacks selected by the resource dispatcher. */
void set_camera_rotation_for_map_scene(void);
void build_display_entries_for_map_state(void);

#endif
