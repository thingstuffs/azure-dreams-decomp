#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"
#include "town/person/object.h"

#include "shared/object_node.h"

/* Sets up TOWN_PERSON_JORDA with Jorda's handlers, animations and descriptor. */
#include "town/person/object_slots.h"

void init_jorda_person(TownObjectRecord *actor, ObjectPosition *unused_position,
                       struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_JORDA, jorda_state_handlers, jorda_script_action_handlers,
                                     jorda_animation_lists, jorda_descriptor);
}
