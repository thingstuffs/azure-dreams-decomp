/* Configure this callback using its own slot, table addresses and state constants. */
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person/object.h"
#include "town/person.h"
#include "town/person/object_slots.h"

/*
 * Registers the object in scene slot 44 with shared tables, sets the sprite palette to 0x2C0 and
 * clears SPRITE_OWN_CLUT.
 */
void configure_actor_slot_44_and_render_state(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, 0x2C, town_slot_33_shared_state_handlers, town_slot_33_shared_indexed_handlers, town_slot_33_shared_animation_tables,
                  town_slot_33_shared_descriptor);
    sprite->clut = CLUT_ROWS(11);
    sprite->flags &= ~SPRITE_OWN_CLUT;
}
