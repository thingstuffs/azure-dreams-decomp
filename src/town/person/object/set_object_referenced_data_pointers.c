#include "common.h"
#include "town/person/actor_data_references_g00663.h"
#include "shared/town_object.h"
#include "town/person/object.h"

/* Sets the object's referenced data pointers to the static data blocks. */
void set_object_referenced_data_pointers(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    *object->animation_tables.as_pps32 = person_replacement_animation_entries;
    object->descriptor->entries[1] = person_replacement_descriptor_entries;
}
