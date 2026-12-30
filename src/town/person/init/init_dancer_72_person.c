#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"
#include "town/person/object.h"
#include "town/person/object_slots.h"

/*
 * Registers the object as TOWN_PERSON_DANCER_72 with shared tables, sets the sprite palette to 4 and
 * clears SPRITE_OWN_CLUT.
 */

void init_dancer_72_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_DANCER_72, mee_kay_dancer_state_handlers,
                                     mee_kay_dancer_script_action_handlers, mee_kay_dancer_animation_lists,
                                     mee_kay_dancer_descriptor);
    sprite->clut = 0x4;
    sprite->flags &= ~SPRITE_OWN_CLUT;
}
