/* Check development flag test records and require all listed flags. */

#include "town/system.h"
#include "town/scene/flags/bitmap_test.h"
#include "common.h"
#include "town/scene/flags/event_checks.h"
#include "town/scene/flags.h"
#include "town/scene/object.h"

/* Set the entry flag and clear the owner flag if the guard passes. */
s32 apply_flag_test_entry(SceneObjectSet *set, s32 choice_index) {
    s16 entryValue;

    entryValue = set->choices.rows[choice_index].script_flag;
    if (entryValue != 0 && check_flag_test_record(set) != 0) {
        set_object_bitmap_bit(entryValue);
        clear_indexed_flag_unless_identifier(set->entry_flag);
        return 1;
    }
    return 0;
}

/* Check whether every flag in the zero-terminated list is set. */
s32 check_all_flags_set(s16 *flag_ids) {
    s16 *flag_id = flag_ids;

    while (*flag_id != 0) {
        if (test_object_bitmap_bit(*flag_id) == 0) {
            break;
        }
        flag_id++;
    }

    return *flag_id == 0;
}
