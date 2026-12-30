#include "shared/town_person_ids.h"
#include "common.h"
#include "town/person.h"
#include "town/scene.h"

/* Registers Nico in slot 11 with the pool tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void init_nico_pool_person(TownObjectRecord *object, ObjectPosition *unused_position,
                           struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_NICO, town_slot_11_state_handlers,
                                     town_slot_11_indexed_handlers, town_slot_11_animation_tables,
                                     town_slot_11_descriptor);
}
