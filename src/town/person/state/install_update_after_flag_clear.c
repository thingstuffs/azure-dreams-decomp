#include "town/person.h"
#include "town/person/object/initialize_object_entries_api.h"
#include "shared/object_index_slots.h"
#include "town/person/state.h"



/* Clears the slot motion ID, starts the target move, initializes the entries and installs reset_menu_state. */
void install_update_after_flag_clear(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    void *updateObject;

    object_index_slots[object->slot].motion_id = 0;
    start_person_target_move(object, position, sprite);
    updateObject = object;
    initialize_object_entries(updateObject, sprite, update_after_flag_clear_heading_entries);
    object->handler = reset_menu_state;
}
