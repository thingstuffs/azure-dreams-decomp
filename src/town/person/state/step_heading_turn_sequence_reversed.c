#include "common.h"
#include "town/person/state.h"
#include "shared/direction.h"

/* Turn the person's heading on by quarter turns in timed steps; each time it comes back to zero, advance the phase. */
void step_heading_turn_sequence_reversed(TownObjectRecord *sequence)
{
    switch ((s16)sequence->sequence_step) {
    case 0:
        sequence->heading = ANGLE_QUARTER_TURN;
        sequence->timer = 3;
        sequence->sequence_step++;
        return;
    case 1:
        if (--sequence->timer != 0) {
            return;
        }
        sequence->heading = ANGLE_HALF_TURN;
        sequence->timer = 3;
        sequence->sequence_step++;
        return;
    case 2:
        if (--sequence->timer != 0) {
            return;
        }
        sequence->heading = 3 * ANGLE_QUARTER_TURN;
        sequence->timer = 3;
        sequence->sequence_step++;
        return;
    case 3:
        if (--sequence->timer != 0) {
            return;
        }
        sequence->heading = 0;
        sequence->timer = 3;
        sequence->sequence_step = 0;
        sequence->phase++;
        return;
    }
}
