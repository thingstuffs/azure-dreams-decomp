#include "town/person.h"
#include "shared/sprite_frame_state.h"

/* Register person slot four with its four data tables. */
#include "town/person/object_slots.h"
#include "town/person/object.h"

void init_person_slot_four(TownObjectRecord *body, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    TownObjectRecord *object = body;

    register_object_slot_with_tables(object, 4, D_800D60C0, D_800D60C4, D_800D6090, D_800D6098);
}
