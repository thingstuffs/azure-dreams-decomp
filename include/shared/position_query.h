#ifndef SHARED_POSITION_QUERY_H
#define SHARED_POSITION_QUERY_H

#include "common.h"

extern s16 terrain_height_limits[ ];

struct SVECTOR;

/* Both height queries store a pointer to the selected plane here. Callers pass the address of this pointer to
 * set_height_and_slope_velocity, which reads the three slope components. */
extern struct SVECTOR *position_query_scratch;

#endif
