#include "shared/town_person_ids.h"
#include "common.h"
#include "town/person.h"

/* Register Aunt with the tables shared with Nada, Shiela and Aunt 74. */
#include "town/person/object_slots.h"
#include "town/person/object.h"

void init_aunt_person(TownObjectRecord *object, ObjectPosition *unused_position,
                      struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_AUNT, town_slot_45_shared_state_handlers,
                                     town_slot_45_shared_indexed_handlers, town_slot_45_shared_animation_tables,
                                     town_slot_45_shared_descriptor);
}
