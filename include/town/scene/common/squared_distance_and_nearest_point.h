#ifndef TOWN_SCENE_COMMON_SQUARED_DISTANCE_AND_NEAREST_POINT_H
#define TOWN_SCENE_COMMON_SQUARED_DISTANCE_AND_NEAREST_POINT_H
/* Squared distance. Shared declarations. */

#include "common.h"
#include "shared/vector.h"
#include "shared/record_ptrs.h"
#include "town/player/coordinates.h"


extern char player_assert_format[];
extern char player_assert_filename[];

SVECTOR *find_nearest_point_3s(SVECTOR *entries, SVECTOR *query_point, s32 entry_count);

#endif
