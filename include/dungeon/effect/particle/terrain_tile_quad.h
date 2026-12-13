#ifndef DUNGEON_EFFECT_PARTICLE_TERRAIN_TILE_QUAD_H
#define DUNGEON_EFFECT_PARTICLE_TERRAIN_TILE_QUAD_H

#include "common.h"
#include "shared/sprite_part_command.h"
#include "sdk/libgte_matrix.h"

/* Quad body allocated by create_terrain_tile_quad for terrain height rendering. */
typedef struct TerrainTileQuadBody {
    SpritePartCommand part;
    u8 pad_0C[4];
    SVECTOR vertices[4];
    u8 pad_30[0x18];
    s16 fade_phase;
    u8 pad_4A[0x2];
    s16 ticks_left;
} TerrainTileQuadBody;

#endif
