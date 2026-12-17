/* Configure this callback using its own slot, table addresses and state constants. */
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"
#include "town/person/object.h"
#include "town/person/object_slots.h"

/*
 * Configures scene slot 73 with the four local tables, stores 4 in render halfword 9, and clears
 * flag 0x100 in halfword 10.
 */

void configure_actor_slot_73_and_render_state(TownObjectRecord *context, ObjectPosition *unused, struct SpriteFrameState *stateWords) {
    register_object_slot_with_tables(context, 0x49, town_actor_slots_70_to_73_shared_state_handlers, town_actor_slots_70_to_73_shared_indexed_handlers, town_actor_slots_70_to_73_shared_animation_tables,
                  town_actor_slots_70_to_73_shared_descriptor);
    stateWords->clut = 0x4;
    stateWords->flags &= ~0x100;
}
