#include "shared/town_person_ids.h"
#include "common.h"
#include "town/person.h"
#include "town/scene.h"

/* Registers Guy in slot 3 with its four setup tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void init_guy_person(TownObjectRecord *object, ObjectPosition *unused_position,
                     struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_GUY, town_slot_3_state_handlers, town_slot_3_indexed_handlers,
                                     town_slot_3_animation_tables, town_slot_3_descriptor);
}
