#ifndef TOWN_MAP_SHADED_TILE_RENDERING_G00594_H
#define TOWN_MAP_SHADED_TILE_RENDERING_G00594_H
/* Shaded tile rendering. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800AF9D8, PD:town/engine:800D1548. */

#include "common.h"
#include "engine/effect.h"
#include "shared/game_work.h"
#include "m2c_compat.h"
#include "shared/dungeon_floor.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"

typedef struct S_func_800AED64_4 {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
    s32 unk_0C;
    u8 pad_10[0x4];
    s32 unk_14;
    s32 unk_18;
    ScanEdge edges[4];
    s32 unk_BC;
    s32 tile_index;
    u8 pad_C4[0x4];
    s32 unk_C8;
    u8 pad_CC[0x8];
    s32 unk_D4;
    u8 pad_D8[0x4];
    s32 unk_DC;
    MapCellVertex v[4];
    u8 pad_100[0x10];
    s32 unk_110;
    s32 unk_114;
    s32 unk_118;
    s32 unk_11C;
    s32 unk_120;
    s32 unk_124;
    s32 unk_128;
    s32 face_height;
    u8 pad_130[0x4];
    s32 unk_134;
    s32 unk_138;
    u8 pad_13C[0x8];
    s32 unk_144;
    u8 pad_148[0x4];
    s32 unk_14C;
    u8 pad_150[0x14];
    s32 unk_164;
    u16 face_vertex_x;
    u16 face_vertex_y;
    u16 face_uv3;
    u8 face_skip;
    u8 face_flags;
    u16 face_normal;
    u16 face_uv2;
    u16 unk_174;
    u16 unk_176;
    u16 unk_178;
    u8 pad_17A[0x2];
    s32 tile_flags;
} S_func_800AED64_4;


/* The tile-texture setter fills these fields in the order copied to a textured quad. */
typedef struct MapTileTextureCoords {
    u8 u0, v0;
    u16 clut;
    u8 u1, v1;
    u16 tpage;
    u8 u2, v2;
    u8 u3, v3;
} MapTileTextureCoords;

/* The renderer copies the first two UVs with their GPU attributes as whole words. */
typedef struct MapTilePacketCoords {
    s32 uv0_clut;
    s32 uv1_tpage;
    u16 uv2;
    u16 uv3;
} MapTilePacketCoords;

typedef struct S_func_800AED64_11 {
    s32 unk_00;
} S_func_800AED64_11;

typedef struct S_func_800AED64_13 {
    u16 unk_00;
    u16 unk_02;
    u16 unk_04;
    u16 unk_06;
    s32 unk_08;
    s32 unk_0C;
    s32 unk_10;
    union {
        s32 s32;
        struct {
            u8 pad_14[0x2];
            u8 unk_16;
        } at_16;
        struct {
            u8 pad_14[0x3];
            s8 unk_17;
        } at_17;
    } unk_14;
} S_func_800AED64_13;

typedef struct S_func_800AED64_16 {
    s32 unk_00;
    s16 unk_04;
} S_func_800AED64_16;

typedef union { S_func_800AED64_4 *ptr; u32 address; } ScratchAddress;

typedef struct Slot800AF9D8 {
    u8 pad00[0x1C];
    s32 position;
    s32 decrement;
    u8 pad24[8];
    s32 remaining;
    s32 increment;
    u8 pad34[8];
    s32 phase;
} Slot800AF9D8;

/* (void *)((MapQuadScratch *)scratch)->chain_address in draw_empty_map_cell_quads */

typedef struct MapQuadVertex {
    u16 x, y, z, pad;
} MapQuadVertex;


typedef struct MapQuadScratch {
    s32 color;
    s32 unused_04;
    s32 edge_x;
    s32 scan_y;
    s32 unused_10;
    s32 min_x;
    s32 max_x;
    ScanEdge edges[4];
    s32 chain_address;
    s32 shade;
    s32 last_shade;
    s32 depth;
    u8 pad_CC[8];
    s32 last_depth;
    s32 unused_D8;
    s32 clip_area;
    MapQuadVertex vertices[4];
    u8 pad_100[0x14];
    s32 step_x;
    s32 step_y;
    s32 map_width;
    s32 map_height;
    s32 x_shift;
    s32 y_shift;
    u8 pad_12C[8];
    s32 cell_x;
    s32 row_base;
    u8 pad_13C[8];
    s32 cell_index;
    u8 pad_148[0x28];
    u16 edge_count;
    u8 pad_172[0xA];
    SVECTOR normal;
    u8 pad_184[0x88];
    union { u16 value; u8 low_byte; } uv_scroll;
} MapQuadScratch;


extern s8 map_tile_uvs[12];
/* Functions defined in this translation unit. */
#include "town/map.h"

#endif
