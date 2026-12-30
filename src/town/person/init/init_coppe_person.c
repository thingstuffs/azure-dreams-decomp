#include "shared/town_person_ids.h"
#include "common.h"
#include "town/person.h"
#include "town/scene.h"

/* Registers Coppe in slot 27 with its four setup tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void init_coppe_person(TownObjectRecord *object, ObjectPosition *unused_position,
                       struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_COPPE, town_slot_27_state_handlers,
                                     town_slot_27_indexed_handlers, town_slot_27_animation_tables,
                                     town_slot_27_descriptor);
}
