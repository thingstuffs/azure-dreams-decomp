#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"

#include "shared/object_node.h"

#include "town/person/object_slots.h"
#include "town/person/object.h"

/* Registers the actor as TOWN_PERSON_GRANNY with its tables. */
void init_granny_person(TownObjectRecord *actor, ObjectPosition *unused_position,
                        struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_GRANNY, granny_state_handlers, granny_script_action_handlers,
                                     granny_animation_lists, granny_descriptor);
}
