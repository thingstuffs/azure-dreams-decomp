#ifndef DUNGEON_EFFECT_MESH_STAR_EDGE_EFFECT_H
#define DUNGEON_EFFECT_MESH_STAR_EDGE_EFFECT_H

#include "common.h"
#include "shared/sprite_part_command.h"

/* Star center body initialized by the owner effect and advanced by
 * initialize_star_effect_sequence. The two arrays hold five planar vertices. */
typedef struct StarSequenceBody {
    s16 mode;
    s16 frame;
    u16 initial_count;
    u8 pad_06[0x4];
    s16 radius;
    s16 base_angle;
    u8 pad_0E[0xE];
    s16 edge_index;
    u16 x[5];
    u8 pad_28[0x2];
    u16 y[5];
    u8 pad_34[0x10];
    SpritePartTexture texture;
} StarSequenceBody;

/* Body of an edge node allocated by initialize_star_effect_sequence. */
typedef struct StarEdgeEffectBody {
    u8 pad_00[0x2];
    s16 remaining_ticks;
    u8 pad_04[0x1A];
    s16 end_x;
    s16 tip_x;
    u8 pad_22[0x8];
    s16 end_y;
    s16 tip_y;
    u8 pad_2E[0x8];
    u8 base_red;
    u8 base_green;
    u8 base_blue;
    u8 pad_39[0x7];
    /* UNION: advance_fading_effect_animation compares the whole +0x40 word of its StarEdgeEffectBody with 0
     * and 0x10000, counts ticks in the low half and steps the phase in the high half of the same word. */
    union { struct { s32 v; } at00; struct { s16 v; } at00u; struct { u16 v; } at00p; struct { u8 pad[0x2]; s16 v; } at02; } phase_and_ticks;   /* overlapping accesses */
    SpritePartTexture texture;
    u8 pad_50[0x8];
    s16 quad_x0;
    s16 quad_x1;
    s16 quad_x2;
    s16 quad_x3;
    s16 quad_y0;
    s16 quad_y1;
    s16 quad_y2;
    s16 quad_y3;
    s16 quad_z0;
    s16 quad_z1;
    s16 quad_z2;
    s16 quad_z3;
} StarEdgeEffectBody;

#endif
