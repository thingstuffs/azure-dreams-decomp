#include "common.h"
#include "shared/entity.h"
#include "town/person/motion_callbacks_api.h"
#include "shared/town_object.h"
#include "town/person/object.h"
#include "town/data.h"
#include "shared/object_index_slots.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "shared/town_person_ids.h"

/* Starts a jump reaction: clears slot 5's motion ID, keeps the person's motion_param and launches the person upward. */
void initialize_bounce_reaction_object(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *sprite) {
    s8 motion_param;

    set_direction_animations((object), sprite, person_reaction_object_entries);
    object_index_slots[TOWN_PERSON_WEEDY].motion_id = 0;
    motion_param = object_index_slots[object->slot].motion_param;
    object->handler = &rise_until_apex_then_advance_position;
    object->work_90 = motion_param;
    motion->velocity_z.v = WORLD_UNITS(-10);
}
