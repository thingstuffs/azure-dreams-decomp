#ifndef DUNGEON_LEVEL_TERRAIN_SURFACE_HEIGHT_G00351_H
#define DUNGEON_LEVEL_TERRAIN_SURFACE_HEIGHT_G00351_H
/* Terrain surface height shared declarations. */

#include "common.h"
#include "shared/scratchpad.h"
#include "shared/game_work.h"
#include "dungeon/level.h"

/* Returns 1 when the query point lies in the quad, 0 when not. */
s32 is_point_in_quad(TerrainQueryScratch *poly);

#endif
