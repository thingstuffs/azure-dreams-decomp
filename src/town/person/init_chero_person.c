#include "shared/town_person_ids.h"
#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object as TOWN_PERSON_CHERO using the four local setup tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void init_chero_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, TOWN_PERSON_CHERO, cellist_state_handlers, cellist_script_action_handlers, cellist_animation_lists, cellist_descriptor);
}
