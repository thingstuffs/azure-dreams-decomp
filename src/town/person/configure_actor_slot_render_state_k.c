/* Configure this callback using its own slot, table addresses and state constants. */
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person/object.h"

extern u8 D_800D71C4[];
extern u8 D_800D71CC[];
extern u8 D_800D71F4[];
extern u8 D_800D71F8[];


/*
 * Configures scene slot 65 with the four local tables, stores 0x2C0 in render halfword 9, and
 * clears flag 0x100 in halfword 10.
 */
#include "town/person/object_slots.h"

void configure_actor_slot_65_and_render_state(TownObjectRecord *context, ObjectPosition *unused, struct SpriteFrameState *stateWords) {
    register_object_slot_with_tables(context, 0x41, D_800D71F4, D_800D71F8, D_800D71C4,
                  D_800D71CC);
    stateWords->clut = 0x2C0;
    stateWords->flags &= ~0x100;
}
