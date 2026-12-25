#include "town/person.h"
#include "town/person/object_slots.h"
#include "town/person/object.h"

/* Register person slot 8 with its four data tables, then point its referenced data at fixed tables. */
void init_person_slot_eight(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, 8, town_slot_8_state_handlers, town_slot_8_indexed_handlers, town_slot_8_animation_tables, town_slot_8_descriptor);
    initialize_object_referenced_data_pointers(object, position, sprite);
}
