/* Configure this callback using its own slot, table addresses and state constants. */
#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"
#include "town/person/object.h"
#include "town/person/object_slots.h"

/*
 * Registers the object as TOWN_PERSON_DANCER_71 with shared tables, sets the sprite palette to 4 and
 * clears SPRITE_OWN_CLUT.
 */

void init_dancer_71_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_DANCER_71, town_actor_slots_70_to_73_shared_state_handlers, town_actor_slots_70_to_73_shared_indexed_handlers, town_actor_slots_70_to_73_shared_animation_tables,
                  town_actor_slots_70_to_73_shared_descriptor);
    sprite->clut = 0x4;
    sprite->flags &= ~SPRITE_OWN_CLUT;
}
