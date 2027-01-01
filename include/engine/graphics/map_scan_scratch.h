#ifndef ENGINE_GRAPHICS_MAP_SCAN_SCRATCH_H
#define ENGINE_GRAPHICS_MAP_SCAN_SCRATCH_H
/* Scratchpad work of the two map renderers, draw_map_cell_mesh (tower) and draw_shaded_map_tiles (town). */
#include "common.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "engine/effect.h"
#include "engine/graphics/lit_mesh.h"

#define GPU_DRAW_MODE_PAGE_MASK 0x9FF

#define MAP_NORMAL_XY_FRACTION_MASK 0xFFF0FFF

/* First part of the scratchpad in both renderers: the scan over the visible cells, line by line between the
 * outline's edges, and the cell face in work. The GTE writes the depths, the flag and the clip area. */
typedef struct MapScanScratch {
    s32 color; /* tint the light is applied to */
    s32 lit_color;
    s32 edge_x;
    s32 scan_y;
    SignedPair16 step; /* the tower's: from the cell to the neighbor a side face looks at; X -1, 0 or 1, Y a row of cells up or down */
    ScratchPair min_x;
    s32 max_x;
    ScanEdge edges[SCAN_EDGE_COUNT];
    u32 *ordering_table; /* the depth buckets of the frame */
    s32 tile_index; /* the town's */
    u8 pad_C4[0x4];
    s32 depth; /* average of the first three corners, then of all four */
    u8 pad_CC[0x8];
    s32 fourth_depth;
    s32 flag; /* the tower's: GTE flag after the projection and the test for faces turned away */
    s32 clip_area; /* negative: the face is turned away */
    MapCellVertex v[4];
    u8 pad_100[0x10];
    s32 flat_color;
    s32 map_width; /* in world units */
    s32 map_height;
    s32 column_mask;
    s32 row_mask;
    s32 x_shift;
    s32 y_shift;
    s32 cell_height;
    u8 pad_130[0x4];
    s32 column;
    s32 row_base; /* index of the row's first cell */
    s32 neighbor_index; /* the tower's, as is min_height */
    u8 pad_140[0x4];
    s32 cell_index;
    s32 min_height; /* a side face with no corner above this height (a smaller Z) is not drawn */
    s32 last_normal; /* the normal lit_color was made for */
} MapScanScratch;

/* Scratchpad of draw_map_cell_mesh. */
typedef struct MapCellMeshScratch {
    MapScanScratch scan;
    u8 pad_150[0x8];
    s32 view_height; /* 0x158 */
    u8 pad_15C[0x8];
    ScratchPair vtx; /* 0x164 */
    u8 pad_168[0x4];
    LitFaceControl face_control; /* 0x16C */
    ScratchPair face_attr; /* 0x170: normal index and packed UV2 */
    u16 active_edges; /* 0x174 */
    u16 draw_mode;
    u16 blend;
    u16 pad_17A;
    u8 *packet_end; /* 0x17C */
} MapCellMeshScratch;

#endif
