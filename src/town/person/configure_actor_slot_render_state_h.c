/* Configure this callback using its own slot, table addresses and state constants. */
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person/object.h"
#include "town/person.h"
#include "town/person/object_slots.h"

/*
 * Configures scene slot 0x15 using the shared tables, writes render word 9 to 0x240, and
 * clears bit 0x100 in render word 10.
 */
void configure_actor_slot_21_and_render_state(TownObjectRecord *context, ObjectPosition *unused, struct SpriteFrameState *stateWords) {
    register_object_slot_with_tables(context, 0x15, town_slot_33_shared_state_handlers, town_slot_33_shared_indexed_handlers, town_slot_33_shared_animation_tables,
                  town_slot_33_shared_descriptor);
    stateWords->clut = 0x240;
    stateWords->flags &= ~0x100;
}
