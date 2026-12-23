#ifndef DUNGEON_EFFECT_SHADED_QUAD_SCRATCH_H
#define DUNGEON_EFFECT_SHADED_QUAD_SCRATCH_H

#include "common.h"
#include "sdk/libgte_matrix.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/sprite_frame_state.h"

/* One TILE_1 slot. Projection writes both coordinates together. The color
 * is copied as a word before the command byte is set for a translucent point. */
typedef struct ProjectedPointPacket {
    u32 tag;
    SpriteColor color;
    s32 xy;
} ProjectedPointPacket;

/* Scratchpad slots of the shaded effect quad renderers. RotMatrix turns the angles into the local
 * matrix, whose translation is the effect position; CompMatrix composes it with the current GTE
 * matrix, ScaleMatrix applies the scale, and RotAverage4 projects the four vertices into the
 * packet (POLY_F4, POLY_G4 or, with the texture words, POLY_GT4), writing its depth cue and flag words here. The point renderers
 * project position instead. The packet is linked into ordering_table at ot_index. */
typedef struct ShadedQuadScratch {
    /* 0x000 */ u8 pad_000[4];
    /* 0x004 */ SVECTOR position; /* RotTransPers input of the point renderers */
    /* 0x00C */ s32 uv_u_start;
    /* 0x010 */ s32 uv_v_start;
    /* 0x014 */ s32 uv_u_extent;
    /* 0x018 */ s32 uv_v_extent;
    /* 0x01C */ void *packet_cursor;
    /* 0x020 */ u8 pad_020[4];
    /* 0x024 */ u32 *ordering_table;
    /* 0x028 */ u16 render_flags;
    /* 0x02A */ u8 pad_02A[0xA];
    /* 0x034 */ VECTOR scale;
    /* 0x044 */ u8 pad_044[0x10];
    /* 0x054 */ MATRIX composed_matrix;
    /* 0x074 */ MATRIX local_matrix;
    /* 0x094 */ SpriteScratchScreenPoint projected_vertices[4]; /* Blume quad projection output */
    /* 0x0A4 */ SVECTOR angles;
    /* 0x0AC */ u16 sprite_offset_x; /* Part offset used while placing the Blume quad. */
    /* 0x0AE */ u16 sprite_offset_y;
    /* 0x0B0 */ SVECTOR vertices[4];
    /* 0x0D0 */ s32 depth_cue;
    /* 0x0D4 */ s32 gte_flag;
    /* 0x0D8 */ u8 pad_0D8[0x20];
    /* 0x0F8 */ SpriteScratchScreenPoint screen_origin; /* project_sprite_entries_to_quads */
    /* 0x0FC */ u8 pad_0FC[4];
    /* 0x100 */ u32 ot_index;
} ShadedQuadScratch;
#define SHADED_QUAD_SCRATCH ((ShadedQuadScratch *)0x1F800000)

/* The linked fragment renderers copy each packed XY word and Z halfword into an
 * eight-byte GTE input, then queue the projected packet by its biased depth. */
typedef struct PackedShadedQuadScratch {
    /* 0x000 */ u8 pad_000[0x18];
    /* 0x018 */ void *packet_cursor;
    /* 0x01C */ u8 pad_01C[4];
    /* 0x020 */ u32 *ordering_table;
    /* 0x024 */ u8 pad_024[4];
    /* 0x028 */ SVECTOR rotation; /* RotMatrix angles of the unscaled quad */
    /* 0x030 */ VECTOR scale; /* ScaleMatrix scale */
    /* 0x040 */ u8 pad_040[0x10];
    /* 0x050 */ MATRIX composed_matrix; /* matrix set into the GTE */
    /* 0x070 */ PackedQuadVertex vertices[4];
    /* 0x090 */ s32 depth_cue;
    /* 0x094 */ s32 gte_flag;
    /* 0x098 */ u8 pad_098[0x28];
    /* 0x0C0 */ u32 ot_index;
    /* 0x0C4 */ u8 pad_0C4[0xC];
    /* 0x0D0 */ MATRIX object_matrix; /* RotMatrix of angles; its translation is the quad position */
    /* 0x0F0 */ u8 pad_0F0[0x10];
    /* 0x100 */ SVECTOR angles;
} PackedShadedQuadScratch;
#define PACKED_SHADED_QUAD_SCRATCH ((PackedShadedQuadScratch *)0x1F800000)

#endif
