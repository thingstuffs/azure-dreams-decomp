#include "common.h"
#include "town/scene/flags/event_checks.h"
#include "town/scene/flags/flag_test_record.h"
#include "town/scene/flags.h"

/* This TOWN module's copy of check_flag_test_record (src/town/scene/flags/check_flag_test_record.c). */

#include "town/scene/flags/bitmap_test.h"

/* Check the record flag only when the global flag is clear. */
s32 check_record_flag_if_global_clear(void *object) {
    FlagTestRecord *record = object;
    s32 flag_set;

    flag_set = 0;
    if (test_object_bitmap_bit(record_flag_global_guard_flag_id) == 0) {
        flag_set = test_object_bitmap_bit(record->flag) != 0;
    }
    return flag_set;
}
