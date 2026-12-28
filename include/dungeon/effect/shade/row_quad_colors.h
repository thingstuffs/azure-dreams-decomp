#ifndef DUNGEON_EFFECT_SHADE_ROW_QUAD_COLORS_H
#define DUNGEON_EFFECT_SHADE_ROW_QUAD_COLORS_H

#include "common.h"
#include "dungeon/effect/rotating_quad.h"

/* Grid points in rows of sixteen; each write sets a point and its partner one row further on. */
extern RotatingQuadVertex particle_quad_vertices[];

/* Packed color words shared by the shaded quad producer and renderer. */
extern SpriteColor row_quad_even_color;
extern SpriteColor row_quad_odd_color;

#endif
