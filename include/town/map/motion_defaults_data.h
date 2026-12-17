#ifndef TOWN_MAP_MOTION_DEFAULTS_DATA_H
#define TOWN_MAP_MOTION_DEFAULTS_DATA_H

#include "common.h"

/* Town map motion defaults at 0x800D20CC; callers pass its address only. */
extern u8 town_map_motion_defaults[];

struct CollisionBounds;
extern struct CollisionBounds town_default_node_bounds;

#endif
