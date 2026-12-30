#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"
#include "town/person/object.h"

#include "shared/object_node.h"

/* Sets up TOWN_PERSON_WEEDY with Weedy's handlers, animations and descriptor. */
#include "town/person/object_slots.h"

void init_weedy_person(TownObjectRecord *actor, ObjectPosition *unused_position,
                       struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_WEEDY, weedy_state_handlers, weedy_script_action_handlers,
                                     weedy_animation_lists, weedy_descriptor);
}
