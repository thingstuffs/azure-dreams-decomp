#include "common.h"
#include "town/person/state.h"


/* Set the person's heading to zero and move on to the next phase. */
void set_flag_object_heading_zero(TownObjectRecord *object) {
    object->heading = 0;
    object->phase++;
}
