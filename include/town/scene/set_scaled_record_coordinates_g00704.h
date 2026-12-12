#ifndef TOWN_SCENE_SET_SCALED_RECORD_COORDINATES_G00704_H
#define TOWN_SCENE_SET_SCALED_RECORD_COORDINATES_G00704_H
/* Set scaled record coordinates. Shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - XB:town/func_8032FE28. */

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "shared/dungeon_delay_views.h"

#include "town/map/variant_data.h"

/* Functions defined in this translation unit. */
void set_scaled_record_coordinates(s32 unused, s32 x, s32 y);
void set_scaled_pointer_value(s32 value);
void set_position_from_tile_and_entry_offsets(s32 unused, u32 x, u32 y);
void set_position_from_half_tiles(s32 unused, s32 value_04, s32 value_08);
void set_selected_entry_position(s32 unused, s32 x, s32 y);
void set_tile_center_destination(s32 unused, s32 x_offset, s32 y_offset);
void set_scaled_destination_coordinates(s32 unused, s32 x, s32 y);

#endif
