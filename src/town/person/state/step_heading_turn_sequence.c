#include "common.h"
#include "town/person/state.h"
#include "shared/direction.h"



/* Steps a timed four-phase value sequence and counts completed cycles. */
void step_heading_turn_sequence(TownObjectRecord *sequence)
{
    s32 value;
    s32 state;

    state = (s16)sequence->sequence_step;
    switch (state) {
    case 0:
        value = 3 * ANGLE_QUARTER_TURN;
        sequence->heading = value;
        sequence->timer = 3;
        sequence->sequence_step++;
        return;
    case 1:
        value = --sequence->timer;
        if (value != 0) {
            return;
        }
        value = 0x800;
        sequence->heading = value;
        sequence->timer = 3;
        sequence->sequence_step++;
        return;
    case 2:
        value = --sequence->timer;
        if (value != 0) {
            return;
        }
        value = 0x400;
        sequence->heading = value;
        sequence->timer = 3;
        sequence->sequence_step++;
        return;
    case 3:
        value = --sequence->timer;
        if ((value << 16) != 0) {
            return;
        }
        value = (u16)sequence->phase;
        sequence->heading = 0;
        sequence->timer = 3;
        sequence->sequence_step = 0;
        value++;
        sequence->phase = value;
        return;
    }
}
