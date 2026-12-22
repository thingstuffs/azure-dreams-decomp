#include "town/person/object_slots.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"
#include "town/person/object.h"






/* Initialize the object with resource 0x4A and set its state to 1. */
void init_reaction_object_slot_clut(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, 0x4A, town_slot_45_shared_state_handlers, town_slot_45_shared_indexed_handlers, town_slot_45_shared_animation_tables, town_slot_45_shared_descriptor);
    sprite->clut = 1;
}
