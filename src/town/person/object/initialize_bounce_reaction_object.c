#include "common.h"
#include "shared/entity.h"
#include "town/person/motion_callbacks_api.h"
#include "shared/town_object.h"
#include "town/person/object.h"
#include "town/data.h"
#include "shared/object_index_slots.h"

#include "town/person/object/initialize_object_entries_api.h"

/* Initializes the object from its table entry and resets the companion state. */
void initialize_bounce_reaction_object(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *sprite) {
    s8 entry_value;

    initialize_object_entries((object), sprite, person_reaction_object_entries);
    object_index_slots[5].motion_id = 0;
    entry_value = object_index_slots[object->slot].motion_param;
    object->handler = &rise_until_apex_then_advance_position;
    object->unk_90 = entry_value;
    motion->velocity_z.v = WORLD_UNITS(-10);
}
