#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"

/* Registers Hunter 52 with the pool tables and sets the sprite's palette offset to 0x40. */
#include "town/person/object_slots.h"
#include "town/person/object.h"

void init_hunter_52_pool_person(TownObjectRecord *object, ObjectPosition *unused_position,
                                struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_HUNTER_52, town_slot_52_state_handlers,
                                     town_slot_52_indexed_handlers, town_slot_52_animation_tables,
                                     town_slot_52_descriptor);
    sprite->clut = CLUT_ROWS(1);
}
