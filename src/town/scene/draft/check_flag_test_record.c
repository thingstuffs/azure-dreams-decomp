#include "common.h"
#include "town/scene/flags/event_checks.h"
#include "town/scene/object.h"
#include "town/scene/flags.h"

#include "town/scene/flags/bitmap_test.h"
#include "town/data.h"

/* Return 1 if the set's entry flag is set while repeat_entry_flag_id is clear, else 0. */
s32 check_flag_test_record(FlagPairObjectSet *set) {
    return test_event_flag_bit(repeat_entry_flag_id) == 0 && test_event_flag_bit(set->entry_flag) != 0;
}
