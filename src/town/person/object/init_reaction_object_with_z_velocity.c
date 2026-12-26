#include "common.h"
#include "shared/entity.h"
#include "town/person/motion_callbacks_api.h"
#include "shared/town_object.h"
#include "town/person/object.h"
#include "town/data.h"

#include "town/person/object/initialize_object_entries_api.h"

/* Initialize the object, clear the global flag, and set its handler and initial offset. */
void init_reaction_object_with_z_velocity(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *sprite) {
    initialize_object_entries((object), sprite, person_reaction_object_entries);
    person_slot_reset_byte = 0;
    object->handler = rise_until_apex_then_advance_position;
    motion->velocity_z.v = WORLD_UNITS(-10);
}
