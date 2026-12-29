#ifndef DUNGEON_EFFECT_SHADE_ROW_QUAD_COLORS_H
#define DUNGEON_EFFECT_SHADE_ROW_QUAD_COLORS_H

#include "common.h"
#include "dungeon/effect/rotating_quad.h"

/* Grid points in rows of sixteen; each write sets a point and its partner one row further on. */
extern RotatingQuadVertex particle_quad_vertices[];

/* Packed color words shared by the shaded quad producer and renderer. */
extern SpriteColor row_quad_even_color;
extern SpriteColor row_quad_odd_color;

/* particle_quad_vertices stores successive rings of the particle grid in contiguous rows. */
enum ParticleGridLayout {
    PARTICLE_GRID_COLUMN_MASK = 0xF, /* Mask a column for wrapping or clear its bits to locate the row start */
    /* Each trail starts a column. Add this stride to reach the same column on the next ring */
    PARTICLE_GRID_COLUMNS = 0x10,
    PARTICLE_GRID_COLOR_PERIOD = 32, /* Swap the edge colors each ring and repeat after two rings */
    PARTICLE_GRID_PARENT_LIMIT = 0x61, /* Only trails below this slot can create another segment */
    PARTICLE_GRID_RELEASE_SLOT = 0x6F, /* This segment releases all trails waiting for the ring to form */
    PARTICLE_GRID_QUAD_LIMIT = 0x71, /* Stop adding pairs of vertices when the grid reaches this many quads */
};

#endif
