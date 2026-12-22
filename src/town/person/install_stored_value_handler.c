#include "common.h"

#include "town/person/state_updates.h"
#include "town/person/object/initialize_object_entries_api.h"
#include "town/person.h"
#include "town/person/object.h"


/* Updates the object using its stored value and installs its next handler. */
void install_stored_value_handler(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    initialize_object_entries(object, sprite, *object->animation_tables.as_pps32);
    object->state_callback = forward_to_select_setup_path;
}
