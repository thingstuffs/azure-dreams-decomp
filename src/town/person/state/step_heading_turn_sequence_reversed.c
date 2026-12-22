#include "common.h"
#include "town/person/state.h"

/* Step headings 0x400, 0x800, 0xC00 and zero, counting completed cycles. */
void step_heading_turn_sequence_reversed(TownObjectRecord *sequence)
{
    s32 value;
    s32 state;

    /* BYTES: the s16 cast reads the state as a signed value for the switch, as in the original. */
    state = (s16)sequence->sequence_step;
    switch (state) {
    case 0:
        value = 0x400;
        sequence->heading = value;
        sequence->timer = 3;
        sequence->sequence_step++;
        return;
    case 1:
        value = --sequence->timer;
        if ((value << 16) != 0) {
            return;
        }
        value = 0x800;
        sequence->heading = value;
        sequence->timer = 3;
        sequence->sequence_step++;
        return;
    case 2:
        value = --sequence->timer;
        if ((value << 16) != 0) {
            return;
        }
        value = 0xC00;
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
        sequence->timer = state;
        sequence->sequence_step = 0;
        value++;
        sequence->phase = value;
        return;
    }
}
