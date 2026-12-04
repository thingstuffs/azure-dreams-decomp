#include "town/person.h"
#include "town/person/object/initialize_object_entries_api.h"
#include "shared/object_index_slots.h"
#include "town/person/state.h"



/* Clears the slot motion ID, starts the target move, initializes the entries and installs reset_menu_state. */
void install_update_after_flag_clear(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *output) {
    void *updateObject;
    SpriteFrameState *stagedUpdateValue;

    object_index_slots[object->slot].motion_id = 0;
    start_person_target_move(object, position, output);
    updateObject = object;
    stagedUpdateValue = output;
    initialize_object_entries(updateObject, stagedUpdateValue, update_after_flag_clear_heading_entries);
    object->handler = reset_menu_state;
}
