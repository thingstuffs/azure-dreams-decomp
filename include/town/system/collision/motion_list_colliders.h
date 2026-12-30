#ifndef TOWN_SYSTEM_COLLISION_MOTION_LIST_COLLIDERS_H
#define TOWN_SYSTEM_COLLISION_MOTION_LIST_COLLIDERS_H
/* Secondary object list shared declarations. */

#include "common.h"
#include "town/system/collision/collider_overlap_tests.h"

extern SceneCollider town_motion_list;

void prepend_motion_list_collider(SceneCollider *collider);
void append_motion_list_collider(SceneCollider *collider);

void update_record_overlap_node(SceneCollider *collider);
s32 has_attached_state_type_1_or_3(SceneCollider *collider);

#endif
