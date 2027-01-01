#ifndef TOWN_MAP_BUILDING_DISPLAY_DATA_H
#define TOWN_MAP_BUILDING_DISPLAY_DATA_H

#include "common.h"
#include "engine/scene/command_words.h"
#include "town/map/building_grid.h"

/* Image IDs used by the building grid exceed four; the full table bound is unknown. */
extern u16 *town_tile_blocks_by_image[];
extern Event6 town_building_quad_textures[];
extern CdReadCommand town_building_tiles_cd_parameters;

#endif
