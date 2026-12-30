#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"

/* Registers Granny in slot 48 and sets the sprite's palette offset to 0x40. */
#include "town/person/object_slots.h"
#include "town/person/object.h"

void init_granny_pool_person(TownObjectRecord *object, ObjectPosition *unused_position,
                             struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_GRANNY, town_slot_48_state_handlers,
                                     town_slot_48_indexed_handlers, town_slot_48_animation_tables,
                                     town_slot_48_descriptor);
    sprite->clut = CLUT_ROWS(1);
}
