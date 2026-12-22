#ifndef TOWN_PLAYER_SQUARED_DISTANCE_G00705_H
#define TOWN_PLAYER_SQUARED_DISTANCE_G00705_H
/* Squared distance. Shared declarations. */

#include "common.h"
#include "shared/vector.h"
#include "shared/record_ptrs.h"
#include "town/player/coordinates.h"


extern s8 player_assert_format[];
extern s8 player_assert_filename[];

/* Functions defined in this file. */
SVECTOR *find_nearest_point_3s(SVECTOR *entries, SVECTOR *eval_context, s32 entry_count);

#endif
