#include "common.h"
#include "shared/town_object.h"
#include "town/person.h"
#include "town/person/actor_data_references_g00663.h"

/* Makes person_linked_object_descriptor_entries the animations that reset_person_animation_and_script_handler gives the person. */
void set_linked_data_pointer(TownObjectRecord *object) {
    object->descriptor->entries[1] = person_linked_object_descriptor_entries;
}
