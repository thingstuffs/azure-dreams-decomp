#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"

/* Registers See with the pool tables and sets the sprite's palette offset to 0x40. */
#include "town/person/object_slots.h"
#include "town/person/object.h"

void init_see_pool_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_SEE, town_slot_59_state_handlers,
                                     town_slot_59_indexed_handlers, town_slot_59_animation_tables,
                                     town_slot_59_descriptor);
    sprite->clut = CLUT_ROWS(1);
}
