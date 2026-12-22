#ifndef SHARED_DUNGEON_HEIGHT_QUERY_H
#define SHARED_DUNGEON_HEIGHT_QUERY_H
#include "common.h"
/* The left-cell query takes world coordinates. The diagonal side query takes tile coordinates. */
s16 check_left_tile_and_center_height(u16 x, u16 y, s16 z);
s16 check_diagonal_side_height(s32 direction, s16 tile_x, s16 tile_y, s16 height);

s32 get_surface_height_at_coordinates(u16 x, u16 y);

#endif
