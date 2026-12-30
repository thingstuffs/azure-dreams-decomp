#ifndef TOWN_MAP_SURFACE_QUERIES_H
#define TOWN_MAP_SURFACE_QUERIES_H

#include "common.h"
#include "sdk/libgte_matrix.h"
#include "shared/entity.h"
#include "shared/fixed_vector.h"
#include "shared/vector.h"
#include "town/scene/corrected_probe_samples_data.h"

enum TownSurfaceEdgeFlags {
    TOWN_CEILING_EXCLUDED = 0x01, /* flags of TownCeilingFace: not in the ceiling query */
    TOWN_FACE_LAST = 0x80
};

/* A wall list ends when the last flag accompanies a group count of one. */
enum TownWallQuery {
    TOWN_FACE_END_MASK = (TOWN_FACE_LAST << 8) | 0xFF,
    TOWN_FACE_END = (TOWN_FACE_LAST << 8) | 1,
    TOWN_WALL_MARGIN = 20,
    TOWN_NO_WALL_Y = 0x7FFF,
    TOWN_NO_WALL_X = 0x7FFF, /* Preserve the missing X wall result when correcting probe offsets */
};

/* The offset query's stack scratch: the summed position followed by unused words. */
typedef struct SurfaceQueryScratch {
    FixedVector3 position;
    s32 unused[3];
} SurfaceQueryScratch;

void update_map_world_extents(void);
s16 find_greatest_surface_y_at_probe(ObjectPosition *vector, SurfaceQueryOffset *entries, s32 entry_index);
int find_lowest_surface_within_range_at(const FixedVector3 *record);
int find_smallest_surface_x_at(const FixedVector3 *record);
int find_greatest_cell_intersection_at(const FixedVector3 *components);
int find_smallest_surface_y_at(const FixedVector3 *components);
int find_greatest_surface_y_at(const FixedVector3 *components);

s16 find_lowest_surface_within_range(int world_x, int world_y, short height);
s16 find_greatest_surface_y_across_tiles(int world_x, int world_y, int world_z);
int find_min_qualifying_plane_height(unsigned int query_x, unsigned int query_y, short query_height,
                                     SVECTOR **plane_out);
short find_smallest_surface_x_across_tiles(int query_x, int query_y, int query_z);
int sign_of_q12_dot_product(TownProbeSample *samples, int index, SVECTOR *weights);
s16 find_smallest_corrected_probe_z(IntVector3 *origin, TownProbeSample *offsets, s32 count, SVECTOR **best_plane,
                                    s32 best_value, SVECTOR *initial_plane);
s16 find_smallest_surface_y_at_probe(struct IntVector3 *position, struct TownProbeSample *offsets, s32 offset_index);
short query_capped_surface_height(struct ObjectPosition *position, struct SVECTOR **plane_out);

/* query_offset_position_minus_x.c */
s16 query_offset_position_minus_x(struct TownProbeSample *vector, struct TownProbeSample *entries, s32 entry_index);

#endif
