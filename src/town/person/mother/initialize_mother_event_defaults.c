#include "common.h"
#include "town/person.h"
#include "shared/direction.h"

/* Gives the object Mother's default origin, state index 2 and a quarter turn as its original heading. */
void init_mother_event_defaults(TownObjectRecord *object) {
    object->origin_x = 1312;
    object->origin_y = 672;
    object->state_index = 2;
    object->origin_heading = ANGLE_QUARTER_TURN;
}
