#ifndef DUNGEON_EFFECT_PARTICLE_DISPLAY_COPY_RECORDS_H
#define DUNGEON_EFFECT_PARTICLE_DISPLAY_COPY_RECORDS_H

#include "common.h"
#include "dungeon/effect/particle.h"

/* One rectangle of video memory in the eight-entry texture tables of the display effects. */
typedef struct {
    u16 x;
    u16 y;
    s16 w;
    s16 h;
} Rect16;

typedef struct {
    Rect16 rect[AFTERIMAGE_SLOT_COUNT];
} RectTable;

#define PLAYER_AFTERIMAGE_RECTS { { { 832, 320, 64, 64 }, { 832, 384, 64, 64 }, { 832, 448, 64, 64 }, { 896, 256, 64, 64 }, { 896, 320, 64, 64 }, { 896, 384, 64, 64 }, { 896, 448, 64, 64 }, { 832, 256, 64, 64 } } }

typedef Rect16 Rect __attribute__((aligned(1)));

/* Packed 12-byte sprite command copied without assuming word alignment. Some particles replace the texture corner
 * in u0 and v0. */
typedef struct PackedResource {
    u8 command_header[8], u0, v0, texture_extents[2];
} __attribute__((packed)) PackedResource;

struct DungeonParameters;

extern PackedResource linked_particle_resource_template;
extern PackedResource linked_particle_alt_resource_template;
extern struct DungeonParameters transition_ellipse_parameters;

#endif
