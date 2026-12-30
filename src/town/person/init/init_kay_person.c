#include "shared/town_person_ids.h"
#include "town/scene/object.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person/object.h"
#include "town/scene.h"
#include "town/person/object_slots.h"
#include "town/scene/object_slots.h"

void init_kay_person(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_KAY, mee_kay_dancer_state_handlers,
                                     mee_kay_dancer_script_action_handlers, mee_kay_dancer_animation_lists,
                                     mee_kay_dancer_descriptor);
    sprite->clut = 2;
    sprite->flags &= ~SPRITE_OWN_CLUT;
}
