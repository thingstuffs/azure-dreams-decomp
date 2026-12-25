#include "common.h"
#include "town/person.h"
#include "shared/direction.h"

/* Set the heading to half a turn and advance the action phase. */
void set_flag_object_heading_half_turn(TownObjectRecord *object) {
    object->heading = ANGLE_HALF_TURN;
    object->phase++;
}
