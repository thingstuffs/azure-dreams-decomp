#ifndef TOWN_MAP_SURFACE_QUERIES_H
#define TOWN_MAP_SURFACE_QUERIES_H

#include "common.h"
#include "shared/entity.h"
#include "shared/fixed_vector.h"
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

/* One 24-byte face in MapGrid.cell_faces, as the surface tests read it: vertices, plane and traversal bytes. The
 * renderers read the same face as LitMeshFace, which has the texture coordinates as words. */
typedef struct TownIndexedSurfaceCell {
    u16 v0;
    u16 v2;
    u16 v4;
    u16 v6;
    u16 uv0;
    u16 clut;
    u16 uv1;
    u16 tpage;
    u16 plane;
    u16 uv2;
    u16 uv3;
    u8 skip; /* low four bits 1: the high four bits count the faces to pass over */
    u8 edge_flags; /* bit 0: not tested, bit 6: no lower faces, bit 7: last face of the cell */
} TownIndexedSurfaceCell;

/* The offset query's stack scratch: the summed position followed by unused words. */
typedef struct SurfaceQueryScratch {
    FixedVector3 position;
    s32 unused[3];
} SurfaceQueryScratch;

void update_map_world_extents(void);
s16 adjust_summed_vector_by_entry_component(ObjectPosition *vector, SurfaceQueryOffset *entries, s32 entry_index);
int find_highest_surface_within_range_at(const FixedVector3 *record);
int find_smallest_surface_x_at(const FixedVector3 *record);
int find_greatest_cell_intersection_at(const FixedVector3 *components);
int find_lowest_surface_height_at(const FixedVector3 *components);
int find_highest_valid_cell_height_at(const FixedVector3 *components);

s16 find_highest_surface_within_range(int world_x, int world_y, short height);
s16 find_highest_valid_cell_height(int world_x, int world_z, int world_y);
int find_min_qualifying_plane_height(unsigned int query_x, unsigned int query_y, short query_height, TownMapVector **plane_out);
short find_smallest_surface_x_across_tiles(int query_x, int query_y, int query_z);
int sign_of_q12_dot_product(TownProbeSample *samples, int index, TownMapVector *weights);
s16 select_lowest_corrected_probe(IntVector3 *origin, TownProbeSample *items, s32 count, TownMapVector **best_item,
                                  s32 best_value, TownMapVector *initial_item);

#endif
