/* actor slot render state. */
#include "town/person/slot_callbacks.h"
#include "town/person/actor_slot_render_state_g00679.h"
#include "shared/sprite_frame_state.h"

/* Registers the object in scene slot 36 using the four local setup tables. */
void initialize_scene_slot_36(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 36, town_slots_26_36_state_handlers, town_slots_26_36_indexed_handlers, town_slots_26_36_animation_tables, town_slots_26_36_descriptor);
}

/*
 * Registers the object in scene slot 26 with shared tables, sets the sprite palette to 0x2C0 and
 * clears SPRITE_OWN_CLUT.
 */
void configure_actor_slot_26_and_render_state(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, 0x1A, town_slots_26_36_state_handlers, town_slots_26_36_indexed_handlers, town_slots_26_36_animation_tables,
                  town_slots_26_36_descriptor);
    sprite->clut = CLUT_ROWS(11);
    sprite->flags &= ~SPRITE_OWN_CLUT;
}
