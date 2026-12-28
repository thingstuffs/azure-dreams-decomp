#include "common.h"
#include "town/person.h"
#include "shared/direction.h"


/* Set the person's heading to a quarter turn and move on to the next phase. */
void set_flag_object_heading_quarter_turn(TownObjectRecord *object) {
    object->heading = ANGLE_QUARTER_TURN;
    object->phase++;
}
