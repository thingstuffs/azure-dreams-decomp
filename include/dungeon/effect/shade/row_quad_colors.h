#ifndef DUNGEON_EFFECT_SHADE_ROW_QUAD_COLORS_H
#define DUNGEON_EFFECT_SHADE_ROW_QUAD_COLORS_H

#include "common.h"
#include "dungeon/effect/rotating_quad.h"

/* Grid points written in pairs sixteen entries apart. */
extern RotatingQuadVertex particle_quad_vertices[];
/* The next row starts at particle_quad_vertices[16]. The packed XY loads use this separate symbol. */
extern RotatingQuadVertex D_80026648[];

/* Packed color words shared by the shaded quad producer and renderer. */
extern SpriteColor row_quad_top_color;
extern SpriteColor row_quad_bottom_color;

#endif
