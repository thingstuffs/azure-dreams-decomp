#include "common.h"
#include "shared/town_object.h"
#include "shared/object_index_slots.h"

#include "town/person.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"
#include "town/person/actor_data_references_g00663.h"
#include "town/data.h"
/* Set the object data pointer and clear its indexed flag before calling apply_object_setup_and_update. */
void replace_object_entry_and_apply_setup(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    object->descriptor->entries[1] = person_replaced_setup_descriptor_entries;
    object_index_slots[object->slot].motion_id = 0;
    apply_object_setup_and_update(object, position, sprite);
}
