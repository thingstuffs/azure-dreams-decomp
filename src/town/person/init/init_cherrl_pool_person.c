#include "shared/town_person_ids.h"
#include "common.h"
#include "town/person.h"
#include "town/scene.h"

/* Registers Cherrl in slot 13 with her pool tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void init_cherrl_pool_person(TownObjectRecord *object, ObjectPosition *unused_position,
                             struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_CHERRL, town_slot_13_state_handlers,
                                     town_slot_13_indexed_handlers, town_slot_13_animation_tables,
                                     town_slot_13_descriptor);
}
