#ifndef SHARED_POSITION_QUERY_H
#define SHARED_POSITION_QUERY_H

#include "common.h"

extern s16 terrain_height_limits[ ];

struct TownVec;

/* Scratch output word for position queries. Both query implementations store
 * through their second argument the surface plane record the query selected
 * (three halfwords, the slope coefficients set_height_and_slope_velocity reads),
 * and callers pass its address to that routine. */
extern struct TownVec *position_query_scratch;

#endif
