#include "common.h"
#include "dungeon/monster/beldo_large.h"


/* Reset the timer and advance each ring segment to its next phase. */
void advance_multi_form_ring_phase(void) {
    ObjectNodeHeader **object_entry;
    s32 object_index;
    MultiFormSegmentRingBody *state;
    u16 count;

    object_index = 0;
    object_entry = multi_form_ring_segments;
    do {
        state = NODE_BODY(*object_entry);
        count = state->phase;

        state->phase_timer = 0;
        state->phase = count + 1;
        object_entry += 1;
        object_index += 1;
    } while (object_index < 0x10);
}
