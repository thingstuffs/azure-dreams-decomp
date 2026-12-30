#ifndef TOWN_SCENE_COMMON_SCENE_POSITION_AND_DESTINATION_SETTERS_H
#define TOWN_SCENE_COMMON_SCENE_POSITION_AND_DESTINATION_SETTERS_H
/* Set the town scene position in tiles, half tiles or tenths of a tile. Some setters measure from the current
 * building's origin or tile center. */

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "shared/dungeon_delay_views.h"

#include "town/map/variant_data.h"

void set_scaled_record_coordinates(s32 unused, s32 x, s32 y);
void set_scene_var_zero_from_step(s32 value);
void set_position_from_tile_and_entry_offsets(s32 unused, u32 x, u32 y);
void set_position_from_half_tiles(s32 unused, s32 half_tile_x, s32 half_tile_y);
void set_scene_xy_from_building_origin(s32 unused, s32 x, s32 y);
void set_tile_center_destination(s32 unused, s32 x_offset, s32 y_offset);
void set_scaled_destination_coordinates(s32 unused, s32 x, s32 y);

#endif
