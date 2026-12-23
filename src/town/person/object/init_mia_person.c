#include "common.h"
#include "shared/town_object.h"
#include "town/person.h"
#include "town/person/object.h"

   /* ((TownObjectRecord *)arg0)->unk_80 in init_mia_person */

#include "town/data.h"
#include "town/person/actor_data_references_g00663.h"

/* Registers the object in scene slot 10 with its tables and sets its second descriptor entry. */
void init_mia_person(TownObjectRecord *object, ObjectPosition *position_unused, struct SpriteFrameState *sprite_unused) {
    register_object_slot_with_tables(object, 0xA, mia_state_handlers, mia_script_action_handlers, mia_animation_lists, &mia_descriptor);
    object->descriptor->entries[1] = mia_initial_descriptor_entries;
}
