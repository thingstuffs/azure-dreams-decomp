#ifndef TOWN_MAP_SURFACE_QUERIES_H
#define TOWN_MAP_SURFACE_QUERIES_H

#include "common.h"
#include "shared/entity.h"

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

int find_highest_surface_within_range_at(const SurfaceQueryPosition *record);
int find_smallest_surface_x_at(const SurfaceQueryPosition *record);
int find_greatest_cell_intersection_at(const SurfaceQueryPosition *components);
int find_lowest_surface_height_at(const SurfaceQueryPosition *components);
int find_highest_valid_cell_height_at(const SurfaceQueryPosition *components);

int find_highest_surface_within_range(int world_x, int world_y, short height);
int find_highest_valid_cell_height(int world_x, int world_z, int world_y);
int find_min_qualifying_plane_height(unsigned int query_x, unsigned int query_y, short query_height, void **plane_out);
short find_smallest_surface_x_across_tiles(int query_x, int query_y, int query_z);
int sign_of_q12_dot_product(int recordTableAddress, int recordIndexOrCoefficient, int componentsOrSum);

#endif
