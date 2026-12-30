#include "shared/town_person_ids.h"
#include "town/person/object_slots.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"
#include "town/person/object.h"

/* Registers the object as TOWN_PERSON_AUNT_74 with shared tables and sets the sprite palette to 1. */
void init_aunt_74_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_AUNT_74, town_slot_45_shared_state_handlers,
                                     town_slot_45_shared_indexed_handlers, town_slot_45_shared_animation_tables,
                                     town_slot_45_shared_descriptor);
    sprite->clut = 1;
}
