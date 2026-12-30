#include "common.h"
#include "shared/object_index_slots.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person/state.h"
#include "town/person/motion/mother_event_hover_and_drift.h"
#include "town/person/object.h"

/* Select mother_event_object_state_heading_entries and clear the mother state field and motion ID. Bob above the
 * ground and add 8 to Y for the first 98 ticks. */
void init_mother_event_object_state(TownObjectRecord *object, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite) {
    object->tail.mother.unk_A0 = 0;
    set_direction_animations(object, sprite, mother_event_object_state_heading_entries);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = hover_person_and_drift_while_timed;
    object->timer = 98;
}
