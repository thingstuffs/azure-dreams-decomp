#ifndef TOWN_MAP_SURFACE_QUERIES_H
#define TOWN_MAP_SURFACE_QUERIES_H

#include "common.h"
#include "sdk/libgte_matrix.h"
#include "shared/entity.h"
#include "shared/fixed_vector.h"
#include "shared/vector.h"
#include "town/scene/corrected_probe_samples_data.h"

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
s16 find_greatest_surface_y_across_tiles(int world_x, int world_z, int world_y);
int find_min_qualifying_plane_height(unsigned int query_x, unsigned int query_y, short query_height, SVECTOR **plane_out);
short find_smallest_surface_x_across_tiles(int query_x, int query_y, int query_z);
int sign_of_q12_dot_product(TownProbeSample *samples, int index, SVECTOR *weights);
s16 find_smallest_corrected_probe_z(IntVector3 *origin, TownProbeSample *items, s32 count, SVECTOR **best_item,
                                  s32 best_value, SVECTOR *initial_item);

#endif
