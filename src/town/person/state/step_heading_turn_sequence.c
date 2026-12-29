#include "common.h"
#include "town/person/state.h"
#include "shared/direction.h"



/* Steps a timed four-phase value sequence and counts completed cycles. */
void step_heading_turn_sequence(TownObjectRecord *sequence)
{
    s32 heading;
    s32 next_phase;
    s32 ticks_left;
    s32 state;

    state = (s16)sequence->sequence_step;
    switch (state) {
    case PERSON_TURN_START:
        heading = 3 * ANGLE_QUARTER_TURN;
        sequence->heading = heading;
        sequence->timer = 3;
        sequence->sequence_step++;
        return;
    case PERSON_TURN_OPPOSITE:
        ticks_left = --sequence->timer;
        if (ticks_left != 0) {
            return;
        }
        heading = ANGLE_HALF_TURN;
        sequence->heading = heading;
        sequence->timer = 3;
        sequence->sequence_step++;
        return;
    case PERSON_TURN_OTHER_SIDE:
        ticks_left = --sequence->timer;
        if (ticks_left != 0) {
            return;
        }
        heading = ANGLE_QUARTER_TURN;
        sequence->heading = heading;
        sequence->timer = 3;
        sequence->sequence_step++;
        return;
    case PERSON_TURN_RETURN:
        ticks_left = --sequence->timer;
        if ((ticks_left << 16) != 0) {
            return;
        }
        next_phase = (u16)sequence->phase;
        sequence->heading = 0;
        sequence->timer = 3;
        sequence->sequence_step = PERSON_TURN_START;
        next_phase++;
        sequence->phase = next_phase;
        return;
    }
}
