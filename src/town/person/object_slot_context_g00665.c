/* Object slot context. */
#include "town/person/slot_callbacks.h"
#include "town/person/object_slot_context_g00665.h"
#include "shared/sprite_frame_state.h"
#include "town/person/object.h"

/* Registers the object in scene slot 47 using the four local setup tables. */
void initialize_scene_slot_47_context(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 47, librarian_shared_state_handlers, librarian_shared_indexed_handlers, librarian_shared_animation_tables, librarian_shared_descriptor);
}

/*
 * Registers the object in scene slot 23 with shared tables, sets the sprite palette to 0x280 and
 * clears SPRITE_OWN_CLUT.
 */
void init_librarian_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, 0x17, librarian_shared_state_handlers, librarian_shared_indexed_handlers, librarian_shared_animation_tables,
                  librarian_shared_descriptor);
    sprite->clut = CLUT_ROWS(10);
    sprite->flags &= ~SPRITE_OWN_CLUT;
}
