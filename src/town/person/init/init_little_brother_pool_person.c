#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"

/* Registers Little Brother in slot 58 and sets the sprite's palette offset to 0x40. */
#include "town/person/object_slots.h"
#include "town/person/object.h"

void init_little_brother_pool_person(TownObjectRecord *object, ObjectPosition *unused_position,
                                     struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_LITTLE_BROTHER, town_slot_58_state_handlers,
                                     town_slot_58_indexed_handlers, town_slot_58_animation_tables,
                                     town_slot_58_descriptor);
    sprite->clut = CLUT_ROWS(1);
}
