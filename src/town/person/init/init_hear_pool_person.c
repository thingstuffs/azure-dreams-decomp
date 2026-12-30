#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"

/* Registers Hear with the pool tables and sets the sprite's palette offset to 0x40. */
#include "town/person/object_slots.h"
#include "town/person/object.h"

void init_hear_pool_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_HEAR, town_slot_60_state_handlers,
                                     town_slot_60_indexed_handlers, town_slot_60_animation_tables,
                                     town_slot_60_descriptor);
    sprite->clut = CLUT_ROWS(1);
}
