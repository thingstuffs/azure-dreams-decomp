#include "common.h"
#include "shared/town_object.h"
#include "town/person.h"
#include "town/person/actor_data_references_g00663.h"

   /* ((TownObjectRecord *)arg0)->unk_80 in set_record_data_pointer */

/* Sets the record's associated data pointer to D_800D6924. */
void set_record_data_pointer(TownObjectRecord *record) {
    record->descriptor->entries[1] = person_record_descriptor_entries;
}
