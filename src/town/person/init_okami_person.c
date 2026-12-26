#include "shared/town_person_ids.h"
#include "common.h"
#include "town/person.h"

#include "shared/object_node.h"

/* Registers the object as TOWN_PERSON_OKAMI using the four local setup tables. */
#include "town/person/object_slots.h"
#include "town/person/object.h"

void init_okami_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, TOWN_PERSON_OKAMI, okami_state_handlers, okami_script_action_handlers, okami_animation_lists, okami_descriptor);
}
