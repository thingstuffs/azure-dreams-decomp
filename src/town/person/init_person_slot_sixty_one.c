#include "town/person.h"
#include "shared/sprite_frame_state.h"

/* Register person slot 61 with its four data tables and set output halfword +0x12. */
#include "town/person/object_slots.h"
#include "town/person/object.h"

void init_person_slot_sixty_one(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *output) {
    register_object_slot_with_tables(object, 0x3D, D_800D6718, D_800D671C, D_800D66E8, D_800D66F0);
    output->clut = 2;
}
