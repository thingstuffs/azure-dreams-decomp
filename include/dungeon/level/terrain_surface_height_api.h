#ifndef DUNGEON_LEVEL_TERRAIN_SURFACE_HEIGHT_API_H
#define DUNGEON_LEVEL_TERRAIN_SURFACE_HEIGHT_API_H
#include "common.h"
#include "dungeon/level/movement_limits.h"

/* The smallest terrain height at world position x, y that is at least min_height and below 0x400; 0x400 when there is
 * none. Defined in dungeon/level/terrain_surface_height_g00351.c. */
s16 sample_terrain_surface_height(u16 x, u16 y, s16 min_height);

/* World coordinate of the centre of a map tile; a tile is TILE_SIZE units wide. */
static inline s32 tile_center(s32 tile) {
    return (tile << TILE_SHIFT) + TILE_SIZE / 2;
}

/* World coordinate of the low edge of a map tile. */
static inline s32 tile_origin(s32 tile) {
    return tile << TILE_SHIFT;
}

/* Signed distance from a world coordinate to the centre of a map tile. */
static inline s32 distance_to_tile_center(s32 tile, s32 position) {
    s32 origin = tile_origin(tile);
    s32 current_origin = position - TILE_SIZE / 2;

    return origin - current_origin;
}
#endif
