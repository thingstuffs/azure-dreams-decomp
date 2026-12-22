#include "town/person.h"
#include "shared/sprite_frame_state.h"

/* Register person slot 61 with its four data tables and set output halfword +0x12. */
#include "town/person/object_slots.h"
#include "town/person/object.h"

void init_person_slot_sixty_one(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, 0x3D, town_slot_45_shared_state_handlers, town_slot_45_shared_indexed_handlers, town_slot_45_shared_animation_tables, town_slot_45_shared_descriptor);
    sprite->clut = 2;
}
