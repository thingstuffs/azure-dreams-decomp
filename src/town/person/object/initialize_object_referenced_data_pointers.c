#include "town/person.h"
#include "town/person/object.h"
#include "town/person/actor_data_references_g00663.h"

/* Initialize the object's referenced data pointers. */
void initialize_object_referenced_data_pointers(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    *object->animation_tables.as_pps32 = person_initial_animation_entries;
    object->descriptor->entries[1] = person_initial_descriptor_entries;
}
