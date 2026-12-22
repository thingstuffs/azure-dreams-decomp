#ifndef TOWN_SCENE_ACTIVE_OBJECT_OVERLAP_G00529_H
#define TOWN_SCENE_ACTIVE_OBJECT_OVERLAP_G00529_H
/* Active object overlap shared declarations. */

#include "common.h"
#include "shared/entity.h"
#include "town/scene/collision.h"

#include "town/person/current_transform_object_data.h"

/* Functions defined in this file. */
s32 offset_boxes_overlap(CollisionBounds *box_a, ObjectPosition *position_a, CollisionBounds *box_b, ObjectPosition *position_b);

#endif
