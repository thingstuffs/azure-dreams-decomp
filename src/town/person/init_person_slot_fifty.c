#include "town/person.h"
#include "shared/sprite_frame_state.h"

/* Register person slot 50 with its four data tables. */
#include "town/person/object_slots.h"
#include "town/person/object.h"

void init_person_slot_fifty(TownObjectRecord *body, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    TownObjectRecord *object = body;

    register_object_slot_with_tables(object, 50, town_slot_50_shared_state_handlers, town_slot_50_shared_indexed_handlers, town_slot_50_shared_animation_tables, town_slot_50_shared_descriptor);
}
