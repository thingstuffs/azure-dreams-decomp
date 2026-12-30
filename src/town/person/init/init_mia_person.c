#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/town_object.h"
#include "town/person.h"
#include "town/person/object.h"

#include "town/data.h"
#include "town/person/animation_list_and_descriptor_switches.h"

/* Registers the object as TOWN_PERSON_MIA with its tables and sets its second descriptor entry. */
void init_mia_person(TownObjectRecord *object, ObjectPosition *unused_position,
                     struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_MIA, mia_state_handlers, mia_script_action_handlers,
                                     mia_animation_lists, &mia_descriptor);
    object->descriptor->entries[1] = mia_initial_descriptor_entries;
}
