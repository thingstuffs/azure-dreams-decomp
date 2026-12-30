#ifndef TOWN_SYSTEM_COLLISION_COLLIDER_OVERLAP_TESTS_H
#define TOWN_SYSTEM_COLLISION_COLLIDER_OVERLAP_TESTS_H
/* Active object overlap shared declarations. */

#include "common.h"
#include "shared/entity.h"
#include "town/scene/collision.h"

#include "town/person/current_transform_object_data.h"

s32 offset_boxes_overlap(CollisionBounds *box_a, ObjectPosition *position_a, CollisionBounds *box_b,
                         ObjectPosition *position_b);

#endif
