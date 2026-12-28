#include "common.h"
#include "shared/town_object.h"
#include "shared/object_index_slots.h"

#include "town/person.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"
#include "town/person/actor_data_references_g00663.h"
#include "town/data.h"
/* Makes person_replaced_setup_descriptor_entries the person's animations, clears its slot's motion ID and applies the
 * setup. */
void replace_object_entry_and_apply_setup(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    object->descriptor->entries[1] = person_replaced_setup_descriptor_entries;
    object_index_slots[object->slot].motion_id = 0;
    reset_person_animation_and_script_handler(object, position, sprite);
}
