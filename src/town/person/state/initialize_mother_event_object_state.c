#include "common.h"
#include "shared/object_index_slots.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person/state.h"
#include "town/person/actor_output_state_g00671.h"
#include "town/person/object.h"


// Initializes the object with mother_event_object_state_heading_entries, clears its status, and starts the countdown of 98 ticks that raises it.
void initialize_mother_event_object_state(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    object->tail.mother.unk_A0 = 0;
    set_direction_animations(object, sprite, mother_event_object_state_heading_entries);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = hover_person_and_drift_while_timed;
    object->timer = 0x62;
}
