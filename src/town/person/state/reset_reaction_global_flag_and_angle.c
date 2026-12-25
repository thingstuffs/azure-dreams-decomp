#include "common.h"
#include "town/person/state.h"

#include "town/data.h"
#include "shared/direction.h"


/* Clear the global flag and set the object's field at 0x6E to 0xC00. */
void reset_reaction_global_flag_and_angle(TownObjectRecord *object) {
    D_800826B8 = 0;
    object->origin_heading = 3 * ANGLE_QUARTER_TURN;
}
