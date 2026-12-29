#include "common.h"
#include "town/scene/flags.h"

#include "town/scene/flags/bitmap_test.h"

/* Copy the old source bit to the target, then set the source. Flag 0 stays clear and flag 1 stays set. */
void copy_flag_state_to_target(s16 sourceId, s16 targetId) {
    if (test_event_flag_bit(sourceId) != 0) {
        set_event_flag_bit(targetId);
    } else {
        clear_event_flag_unless_flag_one(targetId);
    }
    set_event_flag_bit(sourceId);
}
