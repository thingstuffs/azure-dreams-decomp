#include "common.h"
#include "town/person.h"
#include "shared/direction.h"

/* Subtract the angle from 0x400 and return the resulting quarter-turn index modulo four. */
s32 map_angle_to_cardinal_direction(s16 angle) {
    return ((ANGLE_QUARTER_TURN - angle) >> ANGLE_QUADRANT_SHIFT) & 3;
}
