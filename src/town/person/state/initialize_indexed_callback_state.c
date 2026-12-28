#include "common.h"
#include "shared/object_index_slots.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person/state.h"
#include "town/person/action_heading_tables.h"
#include "town/person/object.h"
#include "town/data.h"

// Gives the person person_indexed_callback_entries as animations, clears its motion ID and starts its phase callbacks
// from phase 0.
void initialize_indexed_callback_state(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, person_indexed_callback_entries);
    object_index_slots[object->slot].motion_id = 0;
    object->phase = 0;
    object->sequence_step = 0;
    object->handler = invoke_state_indexed_callback;
    object->timer = 0;
}
