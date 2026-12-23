#ifndef TOWN_PERSON_PERSON_OBJECT_LIFECYCLE_G00659_H
#define TOWN_PERSON_PERSON_OBJECT_LIFECYCLE_G00659_H
/* Person object lifecycle. */

#include "common.h"
#include "town/scene/list_setup.h"
#include "shared/town_object.h"

#include "town/scene/object/unlink_scene_list_node_api.h"
#include "town/system/clear_object_status_and_dispatch_target_api.h"
#include "shared/slus_callbacks.h"





#include "town/menu.h"

extern struct CollisionBounds person_default_collision_bounds;
extern struct CollisionBounds person_index_one_collision_bounds;
extern struct CollisionBounds person_fallback_collision_bounds;
#include "engine/object.h"
#include "town/person/state_updates.h"

/* Functions defined in this file. */
void update_object_position_or_cleanup(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void update_object_motion_and_flags(TownObjectRecord *obj, ObjectPosition *position, SpriteFrameState *sprite);
void initialize_person_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *animation);

#endif
