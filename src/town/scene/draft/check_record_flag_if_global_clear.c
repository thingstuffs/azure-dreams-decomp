#include "common.h"
#include "town/scene/flags/event_checks.h"
#include "town/scene/object.h"
#include "town/scene/flags.h"

/* This TOWN module's copy of check_flag_test_record (src/town/scene/flags/check_flag_test_record.c). */

#include "town/scene/flags/bitmap_test.h"

/* Return 1 if the set's entry flag is set while record_flag_global_guard_flag_id is clear, else 0. */
s32 check_record_flag_if_global_clear(FlagPairObjectSet *set) {
    s32 flag_set;

    flag_set = 0;
    if (test_event_flag_bit(record_flag_global_guard_flag_id) == 0) {
        flag_set = test_event_flag_bit(set->entry_flag) != 0;
    }
    return flag_set;
}
