#include "common.h"
#include "shared/town_object.h"
#include "town/person/object.h"

#include "town/data.h"

/* Give the object Mia's state, script action and animation tables and descriptor, filling in the descriptor's second
 * entry. */
void set_mia_data_tables(TownObjectRecord *object) {
    object->state_handlers = mia_state_handlers;
    object->indexed_handlers = mia_script_action_handlers;
    object->animation_tables.lists = mia_animation_lists;
    object->descriptor = &mia_descriptor;
    mia_descriptor.entries[1] = mia_linked_descriptor_entries;
}
