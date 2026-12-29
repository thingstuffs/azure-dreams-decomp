#ifndef TOWN_MAP_BUILDING_GRID_G00638_H
#define TOWN_MAP_BUILDING_GRID_G00638_H
/* Building grid. */

#include "common.h"
#include "town/map/variant_data.h"

/* 128-by-128 tile IDs shared by the town map and building grid. */
extern u16 town_tile_grid[];


/* Lots 16, 18 and 31 select tile overlays for map variants. The variant's tile entry indexes the texture page,
 * palette and UV coordinates. */



struct GameWork;

extern u16 map_entry_kind_38_slot_16_overlay_tiles[];
extern u16 map_entry_kind_38_slot_31_value_6_tiles[];
extern u16 map_entry_kind_38_slot_31_value_8_tiles[];
extern u16 map_entry_kind_38_slot_31_value_9_tiles[];
extern u16 map_entry_kind_38_slot_31_value_11_tiles[];
extern u16 map_entry_kind_38_slot_31_value_12_tiles[];
extern u16 map_entry_kind_38_slot_18_overlay_tiles[];
extern u16 map_entry_kind_39_slot_16_overlay_tiles[];
typedef struct {
    u16 texture_page;
    u16 palette;
    u8 texture_u;
    u8 texture_v;
} Event6;


#endif
