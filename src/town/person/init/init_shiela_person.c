#include "shared/town_person_ids.h"
#include "town/person/object_slots.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"
#include "town/person/object.h"

/*
 * Registers the object as TOWN_PERSON_SHIELA with shared tables, sets the sprite palette to 3 and sets
 * bounds_index to 2.
 */
void init_shiela_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_SHIELA, town_slot_45_shared_state_handlers,
                                     town_slot_45_shared_indexed_handlers, town_slot_45_shared_animation_tables,
                                     town_slot_45_shared_descriptor);
    sprite->clut = 3;
    object->bounds_index = TOWN_BOUNDS_SHIELA;
}
