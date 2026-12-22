#ifndef TOWN_SCENE_ACTIVE_OBJECT_OVERLAP_G00529_H
#define TOWN_SCENE_ACTIVE_OBJECT_OVERLAP_G00529_H
/* Active object overlap shared declarations. */

#include "common.h"
#include "shared/entity.h"
#include "town/scene/collision.h"

#include "town/person/current_transform_object_data.h"

typedef struct TownMotionListNode {
    struct TownMotionListNode *prev;
    struct TownMotionListNode *next;
    ObjectPosition *position;
    CollisionBounds *bounds;
    struct TownMotionListNode *overlap;
    u8 type;
    u8 active;
    s16 angle;
} TownMotionListNode;

/* Functions defined in this file. */
s32 offset_boxes_overlap(CollisionBounds *box_a, ObjectPosition *offset_a, CollisionBounds *box_b, ObjectPosition *offset_b);

#endif
