/* Configure this callback using its own slot, table addresses and state constants. */
#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person/object.h"
#include "town/person.h"
#include "town/person/object_slots.h"

/*
 * Registers the object as TOWN_PERSON_ORCHID with shared tables, sets the sprite palette to 0x280 and
 * clears SPRITE_OWN_CLUT.
 */
void init_orchid_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_ORCHID, town_slot_50_shared_state_handlers, town_slot_50_shared_indexed_handlers, town_slot_50_shared_animation_tables,
                  town_slot_50_shared_descriptor);
    sprite->clut = CLUT_ROWS(10);
    sprite->flags &= ~SPRITE_OWN_CLUT;
}
