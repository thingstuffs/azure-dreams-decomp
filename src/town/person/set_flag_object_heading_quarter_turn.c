#include "common.h"
#include "town/person.h"
#include "shared/direction.h"


/* Set unk_72 to 0x400 and increment unk_68. */
void set_flag_object_heading_quarter_turn(TownObjectRecord *object) {
    object->heading = ANGLE_QUARTER_TURN;
    object->phase++;
}
