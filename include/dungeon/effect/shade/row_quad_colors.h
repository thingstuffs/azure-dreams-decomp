#ifndef DUNGEON_EFFECT_SHADE_ROW_QUAD_COLORS_H
#define DUNGEON_EFFECT_SHADE_ROW_QUAD_COLORS_H

#include "common.h"
#include "dungeon/effect/rotating_quad.h"

/* Grid points of two rows of sixteen, written in pairs one row apart. */
extern RotatingQuadVertex particle_quad_vertices[];

/* Packed color words shared by the shaded quad producer and renderer. */
extern SpriteColor row_quad_top_color;
extern SpriteColor row_quad_bottom_color;

#endif
