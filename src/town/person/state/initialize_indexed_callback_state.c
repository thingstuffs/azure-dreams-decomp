#include "common.h"
#include "shared/object_index_slots.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person/state.h"
#include "town/person/action_heading_tables.h"
#include "town/person/object.h"
#include "town/data.h"

// Initialize the object, clear its state fields and indexed flag, and set its data pointer.
void initialize_indexed_callback_state(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    initialize_object_entries(object, sprite, person_indexed_callback_entries);
    object_index_slots[object->slot].motion_id = 0;
    object->phase = 0;
    object->sequence_step = 0;
    object->handler = invoke_state_indexed_callback;
    object->timer = 0;
}
