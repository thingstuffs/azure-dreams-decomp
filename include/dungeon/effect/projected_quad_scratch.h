#ifndef DUNGEON_EFFECT_PROJECTED_QUAD_SCRATCH_H
#define DUNGEON_EFFECT_PROJECTED_QUAD_SCRATCH_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgte_matrix.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/vector.h"

/* UNION: render_map_cell_mesh writes a vertex word to vtx and reads
 * its X and Y halves. project_and_queue_textured_quad reads both halves of the
 * xy1 and xy2 words written by RotAverage4 in its packet. The scratch
 * screen points pass through the same projection and copy. The rotating
 * quad creators copy XY words to their children, the update callbacks
 * rotate the same X and Y halves and the drawers copy the words out. */
typedef union ScratchPair {
    s32 word;
    struct { u16 x; u16 y; } parts;
} ScratchPair;

/* The shaded effect drawers project packed screen points into the packet,
 * test their halves for visibility, then fill the interleaved colors. */
typedef struct ProjectedShadedQuad {
    u32 tag;
    SpriteColor color0;
    ScratchPair xy0;
    SpriteColor color1;
    ScratchPair xy1;
    SpriteColor color2;
    ScratchPair xy2;
    SpriteColor color3;
    ScratchPair xy3;
} ProjectedShadedQuad;

/* The same for a Gouraud triangle: three interleaved colors and packed screen points. */
typedef struct ProjectedShadedTriangle {
    u32 tag;
    SpriteColor color0;
    ScratchPair xy0;
    SpriteColor color1;
    ScratchPair xy1;
    SpriteColor color2;
    ScratchPair xy2;
} ProjectedShadedTriangle;

/* UNION: build_shaded_textured_quad stores a packet word whole and then rewrites its halfword and bytes in
 * place in the same packet. project_height_grid_object_quad sets the
 * tag length before preserving it in the full ordering-table link. */
typedef union {
    s32 w;
    struct { u16 uv; u16 attr; } h;
    struct { u8 texel_u; u8 texel_v; } b;
    GpuLinkTag link;
} Word;

/* Four textured corners alternate packed XY and UV words. The upper
 * halves of the first two UV words carry the palette and texture page. */
typedef struct TerrainQuadPacket {
    Word tag;
    SpriteColor color;
    ScratchPair xy0;
    Word uv0;
    ScratchPair xy1;
    Word uv1;
    ScratchPair xy2;
    Word uv2;
    ScratchPair xy3;
    Word uv3;
} TerrainQuadPacket;

/* The same with one color per corner (POLY_GT4). */
typedef struct ShadedTexturedQuad {
    Word tag;
    SpriteColor color0;
    ScratchPair xy0;
    Word uv0;
    SpriteColor color1;
    ScratchPair xy1;
    Word uv1;
    SpriteColor color2;
    ScratchPair xy2;
    Word uv2;
    SpriteColor color3;
    ScratchPair xy3;
    Word uv3;
} ShadedTexturedQuad;

/* Scratchpad slots of the effect renderers that project two to four world vertices with RotTransPers,
 * RotAverage3 or RotAverage4: the SVECTOR vertices at +0x64 give the screen XY words at +0xD8 (copied into the packet),
 * the depth cue and flag words at +0x84/+0x88 and the ordering-table index kept at +0xB4; the line renderers keep the
 * two endpoint depths and average them into ot_index. The packet is linked into ordering_table at that index. */
typedef struct ProjectedQuadScratch {
    /* 0x000 */ u8 pad_000[0x18];
    /* 0x018 */ u32 *ordering_table;
    /* 0x01C */ u8 pad_01C[0x48];
    /* 0x064 */ SVECTOR vertices[4];
    /* 0x084 */ s32 depth_cue;
    /* 0x088 */ s32 gte_flag;
    /* 0x08C */ u8 pad_08C[0x28];
    /* 0x0B4 */ u32 ot_index;
    /* 0x0B8 */ u8 pad_0B8[0x20];
    /* 0x0D8 */ ScratchPair screen[4];
    /* 0x0E8 */ u8 pad_0E8[0xC];
    /* 0x0F4 */ s32 start_depth; /* RotTransPers return for the first endpoint of the line renderers */
    /* 0x0F8 */ s32 end_depth;
    /* 0x0FC */ u8 pad_0FC[0xC];
    /* 0x108 */ UFixed1616 step_x; /* 16.16 interpolation steps of the moving edge */
    /* 0x10C */ UFixed1616 step_y;
    /* 0x110 */ s32 step_z;
} ProjectedQuadScratch;
#define PROJECTED_QUAD_SCRATCH ((ProjectedQuadScratch *)0x1F800000)

#endif
