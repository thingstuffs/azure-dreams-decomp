#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"
#include "town/person/state.h"
#include "town/person/object.h"
#include "town/person/object_slots.h"

// Set up the object as TOWN_PERSON_MEE with shared tables, set the sprite's clut to 0 and clear SPRITE_OWN_CLUT.
void init_mee_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_MEE, mee_kay_dancer_state_handlers,
                                     mee_kay_dancer_script_action_handlers, mee_kay_dancer_animation_lists,
                                     mee_kay_dancer_descriptor);
    sprite->clut = 0;
    sprite->flags &= ~SPRITE_OWN_CLUT;
}
