#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"

/* Configure the actor with mode 13 and its associated tables, then set its state flag. */
#include "town/person/object_slots.h"
#include "town/person/object.h"
#include "town/person/object_slot_context_g00665.h"

void configure_actor_mode_13(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, 0xD, town_actor_mode_13_state_handlers, town_actor_mode_13_indexed_handlers, town_actor_mode_13_animation_tables, &town_actor_mode_13_descriptor);
    actor->bounds_index = 1;
}
