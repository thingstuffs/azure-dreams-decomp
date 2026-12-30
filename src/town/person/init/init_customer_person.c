#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person/object.h"
#include "town/person.h"
#include "town/person/object_slots.h"

void init_customer_person(TownObjectRecord *actor, ObjectPosition *unused_position,
                          struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_CUSTOMER, town_slot_35_shared_state_handlers,
                                     town_slot_35_shared_indexed_handlers, town_slot_35_shared_animation_tables,
                                     town_slot_35_shared_descriptor);
}
