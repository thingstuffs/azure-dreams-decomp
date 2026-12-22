#ifndef TOWN_MAP_MOTION_DEFAULTS_DATA_H
#define TOWN_MAP_MOTION_DEFAULTS_DATA_H

#include "common.h"

#include "town/scene/collision.h"

/* Collision bounds the town map's wandering and paired objects hand to their scene list node. */
extern CollisionBounds town_map_motion_defaults[];

extern struct CollisionBounds town_default_node_bounds;

#endif
