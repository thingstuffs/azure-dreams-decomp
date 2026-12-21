#ifndef TOWN_MAP_BUILDING_GRID_G00638_H
#define TOWN_MAP_BUILDING_GRID_G00638_H
/* Building grid. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800B9C24, CL:town/func_800B9C70, CL:town/func_800B9C90. */

#include "common.h"
#include "town/map/variant_data.h"

/* 128-by-128 tile IDs shared by the town map and building grid. */
extern u16 town_tile_grid[];


/* Functions defined in this translation unit. */



struct GameWork;

extern u16 map_entry_kind_38_slot_16_overlay_tiles[];
extern u16 map_entry_kind_38_slot_31_variant_0_tiles[];
extern u16 map_entry_kind_38_slot_31_variant_2_tiles[];
extern u16 map_entry_kind_38_slot_31_variant_3_tiles[];
extern u16 map_entry_kind_38_slot_31_variant_5_tiles[];
extern u16 map_entry_kind_38_slot_31_variant_6_tiles[];
extern u16 map_entry_kind_38_slot_18_overlay_tiles[];
extern u16 map_entry_kind_39_slot_16_overlay_tiles[];
extern u8 D_800133A6;
extern u8 D_800133BA;
extern u8 D_800133C8;
extern u8 D_800133E6;
typedef struct {
    u16 texture_page;
    u16 palette;
    u8 texture_u;
    u8 texture_v;
} Event6;

typedef struct TownFourWords {
    s32 value[4];
} TownFourWords;


#endif
