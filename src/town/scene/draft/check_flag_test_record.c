#include "common.h"
#include "town/scene/flags/event_checks.h"
#include "town/scene/object.h"
#include "town/scene/flags.h"

#include "town/scene/flags/bitmap_test.h"
#include "town/data.h"

/* Check the record flag only when the global flag is clear. */
s32 check_flag_test_record(SceneObjectSet *set) {
    return test_object_bitmap_bit(repeat_entry_flag_id) == 0 && test_object_bitmap_bit(set->entry_flag) != 0;
}
