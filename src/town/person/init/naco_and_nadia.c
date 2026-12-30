/* actor slot render state. */
#include "shared/town_person_ids.h"
#include "town/person/slot_callbacks.h"
#include "town/person/init/naco_and_nadia.h"
#include "shared/sprite_frame_state.h"

/* Register Naco with the same tables as Nadia. */
void init_naco_person(TownObjectRecord *object, ObjectPosition *unused_position,
                      struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_NACO, town_slots_26_36_state_handlers,
                                     town_slots_26_36_indexed_handlers, town_slots_26_36_animation_tables,
                                     town_slots_26_36_descriptor);
}

/*
 * Registers the object as TOWN_PERSON_NADIA with shared tables, sets the sprite palette to 0x2C0 and
 * clears SPRITE_OWN_CLUT.
 */
void init_nadia_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_NADIA, town_slots_26_36_state_handlers,
                                     town_slots_26_36_indexed_handlers, town_slots_26_36_animation_tables,
                                     town_slots_26_36_descriptor);
    sprite->clut = CLUT_ROWS(11);
    sprite->flags &= ~SPRITE_OWN_CLUT;
}
