#ifndef TOWN_MAP_STATE_DATA_H
#define TOWN_MAP_STATE_DATA_H

#include "common.h"
s32 town_map_tag(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern u8 town_map_marker_sprite_source;
extern u8 town_map_countdown_ticks[];
extern u8 town_map_status;
extern u8 town_resource_command[12];

extern u8 D_80037714;
#include "town/map/body.h"
extern const WindowParameters *town_map_window_parameters[];
extern TownMapUpdate town_map_next_updates[];
extern void *town_map_state_values[];
extern u8 town_map_confirm_script[];
extern u8 town_map_cancel_script[];
#endif
