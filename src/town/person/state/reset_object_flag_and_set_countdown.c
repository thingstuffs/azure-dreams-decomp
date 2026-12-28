#include "common.h"
#include "town/person/state.h"
#include "town/data.h"
#include "shared/direction.h"


/* Clears person_slot_reset_byte and sets the person's origin heading to a quarter turn. */
void reset_person_slot_flag_and_angle(TownObjectRecord *object) {
    person_slot_reset_byte = 0;
    object->origin_heading = ANGLE_QUARTER_TURN;
}
