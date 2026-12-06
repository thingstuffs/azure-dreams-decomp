#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"

#include "shared/object_node.h"

/* Configure the actor with type 0x30 and its data tables. */
#include "town/person/object_slots.h"
#include "town/person/object.h"

void init_granny_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, 0x30, granny_state_handlers, granny_script_action_handlers, granny_animation_lists, granny_descriptor);
}
