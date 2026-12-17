#ifndef TOWN_MAP_BUILDING_DISPLAY_DATA_H
#define TOWN_MAP_BUILDING_DISPLAY_DATA_H

#include "common.h"
#include "town/map/building_grid_g00638.h"

/* Image IDs used by the building grid exceed four; the full table bound is unknown. */
extern u16 *town_tile_blocks_by_image[];
extern Event6 town_building_events_by_kind[];
extern u32 town_building_tiles_cd_parameters[2];

/* Type flags select one of eight weights using bits 3 through 5. */
typedef struct TownBuildingTypeWeights {
    u8 by_type[8];
} TownBuildingTypeWeights;

extern TownBuildingTypeWeights enabled_record_type_weights;

#endif
