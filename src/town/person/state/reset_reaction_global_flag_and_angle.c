#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_person_ids.h"
#include "town/person/state.h"

#include "town/data.h"
#include "shared/direction.h"

/* Clear Nico's motion number and set the person's origin heading to three quarters of a turn. */
void clear_nico_motion_and_set_origin_heading(TownObjectRecord *object) {
    object_index_slots[TOWN_PERSON_NICO].motion_id = 0;
    object->origin_heading = 3 * ANGLE_QUARTER_TURN;
}
