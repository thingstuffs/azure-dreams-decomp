#include "common.h"
#include "shared/town_object.h"
#include "town/person.h"
#include "town/person/actor_data_references_g00663.h"

   /* ((S_800CB060_0 *)arg0)->unk_80 in set_linked_data_pointer */

/* Set the object's linked data pointer to D_800D6960. */
void set_linked_data_pointer(TownObjectRecord *object) {
    object->descriptor->entries[1] = person_linked_object_descriptor_entries;
}
