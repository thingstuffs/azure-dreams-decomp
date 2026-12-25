#ifndef TOWN_MAP_SHADED_TILE_RENDERING_G00594_H
#define TOWN_MAP_SHADED_TILE_RENDERING_G00594_H
/* Shaded tile rendering. */

#include "engine/graphics/sprite_packet.h"
#include "common.h"
#include "shared/dungeon_trail_views.h"
#include "town/map/surface_queries.h"
#include "engine/effect.h"
#include "shared/game_work.h"
#include "shared/dungeon_floor.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"

/* Scratchpad of render_shaded_map_tiles. The GTE projection fills the two depths and the clip area. The
 * empty-cell pass reuses this storage with its own edge count and normal. */
typedef struct ShadedTileScratch {
    s32 base_color;
    s32 lit_color;
    s32 edge_x;
    s32 scan_y;
    u8 pad_10[0x4];
    s32 min_x;
    s32 max_x;
    ScanEdge edges[4];
    u32 *ordering_table; /* the depth buckets of the frame */
    s32 tile_index;
    u8 pad_C4[0x4];
    s32 depth;
    u8 pad_CC[0x8];
    s32 fourth_depth;
    u8 pad_D8[0x4];
    s32 clip_area;
    MapCellVertex v[4];
    u8 pad_100[0x10];
    s32 flat_color;
    s32 step_x;
    s32 step_y;
    s32 max_column;
    s32 max_row;
    s32 x_shift;
    s32 y_shift;
    s32 face_height;
    u8 pad_130[0x4];
    s32 cell_x;
    s32 row_base;
    u8 pad_13C[0x8];
    s32 cell_index;
    u8 pad_148[0x4];
    s32 last_normal;
    u8 pad_150[0x14];
    u8 *packet_limit;
    u16 face_vertex_x;
    u16 face_vertex_y;
    u16 face_uv3;
    u8 face_skip;
    u8 face_flags;
    u16 face_normal;
    u16 face_uv2;
    u16 edge_count;
    u16 draw_mode;
    u16 draw_flags;
    u8 pad_17A[0x2];
    s32 tile_flags;
} ShadedTileScratch;


/* UNION: set_texture_quad_32_uv stores the two coordinates of a corner as bytes, render_shaded_map_tiles copies
 * the pair into the packet as a halfword. */
typedef union MapTileCorner {
    struct { u8 u, v; } bytes;
    u16 uv;
} MapTileCorner;

/* Texture coordinates of the flat map tile, in the order of a textured quad: the first two corners carry the
 * palette and the texture page. */
typedef struct MapTileTextureCoords {
    PacketTexel uv0_clut;
    PacketTexel uv1_tpage;
    MapTileCorner uv2;
    MapTileCorner uv3;
} MapTileTextureCoords;

/* UNION: render_shaded_map_tiles uses the scratchpad base both as an address to OR offsets into and as a
 * record pointer; casts do not match. */
typedef union { ShadedTileScratch *ptr; u32 address; } ScratchAddress;

typedef struct MapQuadScratch {
    s32 color;
    s32 unused_04;
    s32 edge_x;
    s32 scan_y;
    s32 unused_10;
    s32 min_x;
    s32 max_x;
    ScanEdge edges[4];
    u32 *chain_tag;
    s32 shade;
    s32 last_shade;
    u32 depth;
    u8 pad_CC[8];
    s32 last_depth;
    s32 unused_D8;
    s32 clip_area;
    DungeonVertex vertices[4];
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
    u16 uv_scroll;
} MapQuadScratch;


extern MapTileTextureCoords map_tile_uvs;
/* Functions defined in this file. */
#include "town/map.h"

#endif
