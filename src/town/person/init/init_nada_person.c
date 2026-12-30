#include "shared/town_person_ids.h"
#include "town/person.h"
#include "shared/sprite_frame_state.h"

/* Register TOWN_PERSON_NADA with its four data tables and set output halfword +0x12. */
#include "town/person/object_slots.h"
#include "town/person/object.h"

void init_nada_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_NADA, town_slot_45_shared_state_handlers,
                                     town_slot_45_shared_indexed_handlers, town_slot_45_shared_animation_tables,
                                     town_slot_45_shared_descriptor);
    sprite->clut = 2;
}
