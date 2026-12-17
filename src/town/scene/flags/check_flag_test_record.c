#include "common.h"
#include "town/scene/flags/event_checks.h"
#include "town/scene/flags/flag_test_record.h"
#include "town/scene/flags.h"

#include "town/scene/flags/bitmap_test.h"
#include "town/data.h"

/* Check the record flag only when the global flag is clear. */
s32 check_flag_test_record(void *object) {
    FlagTestRecord *record = object;
    s32 flag_set;

    flag_set = 0;
    if (test_object_bitmap_bit((*(__typeof__(repeat_entry_flag_id) *)0x800160B2)) == 0) {
        flag_set = test_object_bitmap_bit(record->flag) != 0;
    }
    return flag_set;
}
