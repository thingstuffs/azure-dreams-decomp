#ifndef TOWN_MAP_MOTION_DEFAULTS_DATA_H
#define TOWN_MAP_MOTION_DEFAULTS_DATA_H

#include "common.h"

#include "town/scene/collision.h"

/* Shared collision bounds for the random wanderer, the slot 0 bird and the looping sprite. */
extern CollisionBounds town_map_actor_bounds[];

extern struct CollisionBounds town_default_node_bounds;

#endif
