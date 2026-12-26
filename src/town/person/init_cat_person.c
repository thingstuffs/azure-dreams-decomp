#include "shared/town_person_ids.h"
#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object as TOWN_PERSON_CAT using the four local setup tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void init_cat_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, TOWN_PERSON_CAT, town_slot_68_state_handlers, town_slot_68_indexed_handlers, town_slot_68_animation_tables, town_slot_68_descriptor);
}
