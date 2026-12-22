#include "common.h"
#include "town/person.h"

/* Set the heading to half a turn and advance the action phase. */
void set_flag_object_heading_half_turn(TownObjectRecord *object) {
    object->heading = 0x800;
    object->phase++;
}
