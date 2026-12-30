/* Object slot context. */
#include "shared/town_person_ids.h"
#include "town/person/slot_callbacks.h"
#include "town/person/object_slot_context_g00665.h"
#include "shared/sprite_frame_state.h"
#include "town/person/object.h"

/* Sets up the object as TOWN_PERSON_GRANDPA using the librarian's shared tables. */
void init_grandpa_person(TownObjectRecord *object, ObjectPosition *unused_position,
                         struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_GRANDPA, grandpa_and_dr_hal_state_handlers,
                                     grandpa_and_dr_hal_indexed_handlers, grandpa_and_dr_hal_animation_tables,
                                     grandpa_and_dr_hal_descriptor);
}

/*
 * Registers the object as TOWN_PERSON_DR_HAL with shared tables, sets the sprite palette to 0x280 and
 * clears SPRITE_OWN_CLUT. Stands behind the counter of the library.
 */
void init_dr_hal_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_DR_HAL, grandpa_and_dr_hal_state_handlers,
                                     grandpa_and_dr_hal_indexed_handlers, grandpa_and_dr_hal_animation_tables,
                                     grandpa_and_dr_hal_descriptor);
    sprite->clut = CLUT_ROWS(10);
    sprite->flags &= ~SPRITE_OWN_CLUT;
}
