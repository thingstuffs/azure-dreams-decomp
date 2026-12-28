#include "common.h"
#include "town/scene/flags.h"

#include "town/scene/flags/bitmap_test.h"

/* Updates the target based on the source's state, then updates the source. */
void copy_flag_state_to_target(s16 sourceId, s16 targetId) {
    if (test_event_flag_bit(sourceId) != 0) {
        set_event_flag_bit(targetId);
    } else {
        clear_event_flag_unless_flag_one(targetId);
    }
    set_event_flag_bit(sourceId);
}
