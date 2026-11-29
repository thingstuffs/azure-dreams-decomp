#ifndef TOWN_MAP_SURFACE_QUERIES_H
#define TOWN_MAP_SURFACE_QUERIES_H

#include "shared/entity.h"

/* Three fixed-point coordinates assembled by the caller for a surface query. */
typedef struct SurfaceQueryPosition {
    Fixed1616 x;
    Fixed1616 y;
    Fixed1616 z;
} SurfaceQueryPosition;

int find_highest_surface_within_range_at(const SurfaceQueryPosition *record);
int find_smallest_surface_x_at(const SurfaceQueryPosition *record);
int find_greatest_cell_intersection_at(const SurfaceQueryPosition *components);
int find_lowest_surface_height_at(const SurfaceQueryPosition *components);
int find_highest_valid_cell_height_at(const SurfaceQueryPosition *components);

#endif
