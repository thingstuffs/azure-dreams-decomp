#include "common.h"
#include "town/person/state.h"

#include "town/data.h"
#include "shared/direction.h"


/* Clear a global value and set the person's origin heading to three quarters of a turn. */
void reset_reaction_global_flag_and_angle(TownObjectRecord *object) {
    D_800826B8 = 0;
    object->origin_heading = 3 * ANGLE_QUARTER_TURN;
}
