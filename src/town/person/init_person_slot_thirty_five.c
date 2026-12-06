#include "town/person.h"
#include "shared/sprite_frame_state.h"

/* Register person slot 35 with its four data tables. */
#include "town/person/object_slots.h"
#include "town/person/object.h"

void init_person_slot_thirty_five(TownObjectRecord *body, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    TownObjectRecord *object = body;

    register_object_slot_with_tables(object, 35, D_800D57A4, D_800D57A8, D_800D5774, D_800D577C);
}
