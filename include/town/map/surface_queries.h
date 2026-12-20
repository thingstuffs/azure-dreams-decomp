#ifndef TOWN_MAP_SURFACE_QUERIES_H
#define TOWN_MAP_SURFACE_QUERIES_H

#include "common.h"
#include "shared/entity.h"
#include "shared/vector.h"
#include "town/scene/corrected_probe_samples_data.h"

/* Signed components shared by side and height searches over the indexed surface map. */
typedef struct TownVec {
    s16 x;
    s16 y;
    s16 z;
    s16 pad;
} TownMapVector;

/* The relocated map geometry supplies vertices and plane normals as
 * eight-byte vectors. Height tests read Z as signed. */
typedef struct Vec8 {
    u32 xy;
    s16 z;
    s16 pad;
} Vec8;

/* One 24-byte face in MapGrid.cell_faces. The renderer reads packed UV
 * words. Surface tests read the plane index and traversal flags. */
typedef struct TownIndexedSurfaceCell {
    u16 v0;
    u16 v2;
    u16 v4;
    u16 v6;
    s32 uv0_clut;
    s32 uv1_tpage;
    u16 plane;
    u16 uv2;
    u16 uv3;
    u16 flags;
} TownIndexedSurfaceCell;

/* Three fixed-point coordinates assembled by the caller for a surface query. */
typedef struct SurfaceQueryPosition {
    Fixed1616 x;
    Fixed1616 y;
    Fixed1616 z;
} SurfaceQueryPosition;

/* One 16-byte entry of a table of integer offsets added to a query position (the fourth word is unused). */
typedef struct SurfaceQueryOffset {
    s32 x;
    s32 y;
    s32 z;
    s32 pad;
} SurfaceQueryOffset;

/* The offset query's stack scratch: the summed position followed by unused words. */
typedef struct SurfaceQueryScratch {
    SurfaceQueryPosition position;
    s32 unused[3];
} SurfaceQueryScratch;

void update_map_world_extents(void);
int find_highest_surface_within_range_at(const SurfaceQueryPosition *record);
int find_smallest_surface_x_at(const SurfaceQueryPosition *record);
int find_greatest_cell_intersection_at(const SurfaceQueryPosition *components);
int find_lowest_surface_height_at(const SurfaceQueryPosition *components);
int find_highest_valid_cell_height_at(const SurfaceQueryPosition *components);

int find_highest_surface_within_range(int world_x, int world_y, short height);
int find_highest_valid_cell_height(int world_x, int world_z, int world_y);
int find_min_qualifying_plane_height(unsigned int query_x, unsigned int query_y, short query_height, TownMapVector **plane_out);
short find_smallest_surface_x_across_tiles(int query_x, int query_y, int query_z);
int sign_of_q12_dot_product(int recordTableAddress, int index, TownMapVector *weights);
s16 select_lowest_corrected_probe(IntVector3 *origin, Vec4i *items, s32 count, TownMapVector **best_item,
                                  s32 best_value, TownMapVector *initial_item);

#endif
