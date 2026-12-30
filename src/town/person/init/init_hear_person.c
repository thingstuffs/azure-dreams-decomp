#include "shared/town_person_ids.h"
#include "common.h"
#include "town/person.h"
#include "town/scene.h"

/* Registers Hear with the slot 60 context tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void init_hear_person(TownObjectRecord *object, ObjectPosition *unused_position,
                      struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_HEAR, town_slot_60_context_state_handlers,
                                     town_slot_60_context_indexed_handlers, town_slot_60_context_animation_tables,
                                     town_slot_60_context_descriptor);
}
