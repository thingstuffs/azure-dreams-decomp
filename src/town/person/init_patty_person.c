#include "shared/town_person_ids.h"
#include "town/person.h"
#include "town/person/object_slots.h"
#include "town/person/object.h"

/* Register TOWN_PERSON_PATTY with its four data tables, then point its referenced data at fixed tables. */
void init_patty_person(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_PATTY, town_slot_8_state_handlers, town_slot_8_indexed_handlers, town_slot_8_animation_tables, town_slot_8_descriptor);
    initialize_object_referenced_data_pointers(object, position, sprite);
}
