#ifndef TOWN_PERSON_REVERSED_COLLIDER_SETUP_AND_BOUNDS_H
#define TOWN_PERSON_REVERSED_COLLIDER_SETUP_AND_BOUNDS_H
/* Set the object's height for the map and face its collider opposite its heading. Choose between two collision
 * bounds by angle. */

#include "common.h"
#include "slus/town_map_selection_data.h"
#include "shared/dungeon_delay_views.h"
#include "town/scene/list_setup.h"
#include "shared/town_object.h"

#include "town/system/collision/collider_overlap_tests.h"

extern CollisionBounds transform_collision_bounds[];
extern s16 transform_reference_angle;

CollisionBounds *get_transform_entry_by_index(s32 entry_index);
void set_map_height_and_init_reversed_collider(TownObjectRecord *object_data, ObjectPosition *motion);
void select_collision_bounds_by_angle(TownObjectRecord *object);

#endif
