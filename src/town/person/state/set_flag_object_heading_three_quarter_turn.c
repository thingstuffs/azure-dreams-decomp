#include "common.h"
#include "town/person/state.h"
#include "shared/direction.h"


/* Sets the person's heading to three quarters of a turn and moves on to the next phase. */
void set_flag_object_heading_three_quarter_turn(TownObjectRecord *object) {
    object->heading = 3 * ANGLE_QUARTER_TURN;
    object->phase++;
}
