#include "common.h"
#include "town/person/state.h"
#include "shared/direction.h"

/* Turn the person's heading on by quarter turns in timed steps; each time it comes back to zero, advance the phase. */
void step_heading_turn_sequence_reversed(TownObjectRecord *sequence) {
    switch ((s16)sequence->sequence_step) {
    case PERSON_TURN_START:
        sequence->heading = ANGLE_QUARTER_TURN;
        sequence->timer = 3;
        sequence->sequence_step++;
        return;
    case PERSON_TURN_OPPOSITE:
        if (--sequence->timer != 0) {
            return;
        }
        sequence->heading = ANGLE_HALF_TURN;
        sequence->timer = 3;
        sequence->sequence_step++;
        return;
    case PERSON_TURN_OTHER_SIDE:
        if (--sequence->timer != 0) {
            return;
        }
        sequence->heading = 3 * ANGLE_QUARTER_TURN;
        sequence->timer = 3;
        sequence->sequence_step++;
        return;
    case PERSON_TURN_RETURN:
        if (--sequence->timer != 0) {
            return;
        }
        sequence->heading = 0;
        sequence->timer = 3;
        sequence->sequence_step = PERSON_TURN_START;
        sequence->phase++;
        return;
    }
}
