/* Object slot context. */
#include "town/person/slot_callbacks.h"
#include "town/person/object_slot_context_g00665.h"
#include "shared/sprite_frame_state.h"
#include "town/person/object.h"

/* Registers the object in scene slot 47 using the four local setup tables. */
void initialize_scene_slot_47_context(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 47, librarian_shared_state_handlers, librarian_shared_indexed_handlers, librarian_shared_animation_tables, librarian_shared_descriptor);
}

/*
 * Registers scene slot 0x17 using the four local tables, sets render halfword 9 to 0x280, and
 * clears flag 0x100 in halfword 10.
 */
void init_librarian_person(TownObjectRecord *context, ObjectPosition *unused, struct SpriteFrameState *stateWords) {
    register_object_slot_with_tables(context, 0x17, librarian_shared_state_handlers, librarian_shared_indexed_handlers, librarian_shared_animation_tables,
                  librarian_shared_descriptor);
    stateWords->clut = 0x280;
    stateWords->flags &= ~0x100;
}
