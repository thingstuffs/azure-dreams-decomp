#include "shared/town_person_ids.h"
#include "common.h"
#include "town/person.h"
#include "town/scene.h"

/* Registers newborn Koh in the player slot with the slot 1 tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void init_newborn_koh_person(TownObjectRecord *object, ObjectPosition *unused_position,
                             struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_PLAYER, town_slot_1_state_handlers,
                                     town_slot_1_indexed_handlers, town_slot_1_animation_tables,
                                     town_slot_1_descriptor);
}
