#include "common.h"
#include "dungeon/monster/beldo_large.h"

/* Reset the timer and advance each ring segment to its next phase. */
void advance_multi_form_ring_phase(void) {
    s32 object_index;
    MultiFormSegmentRingBody *segment;

    for (object_index = 0; object_index < BELDO_RING_SEGMENT_COUNT; object_index++) {
        segment = NODE_BODY(multi_form_ring_segments[object_index]);
        segment->phase_timer = 0;
        segment->phase++;
    }
}
