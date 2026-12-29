/* Check development flag test records and require all listed flags. */

#include "town/system.h"
#include "town/scene/flags/bitmap_test.h"
#include "common.h"
#include "town/scene/flags/event_checks.h"
#include "town/scene/flags.h"
#include "town/scene/object.h"

/* When the guard passes, set the choice's script flag, clear the set's entry flag unless it is 1, and return 1. */
s32 set_choice_flag_if_flag_test_passes(FlagPairObjectSet *set, s32 choice_index) {
    s16 script_flag;

    script_flag = set->choices.rows[choice_index].script_flag;
    if (script_flag != 0 && check_flag_test_record(set) != 0) {
        set_event_flag_bit(script_flag);
        clear_event_flag_unless_flag_one(set->entry_flag);
        return 1;
    }
    return 0;
}

/* Check whether every flag in the zero-terminated list is set. */
s32 check_all_flags_set(s16 *flag_ids) {
    s16 *flag_id = flag_ids;

    while (*flag_id != 0) {
        if (test_event_flag_bit(*flag_id) == 0) {
            break;
        }
        flag_id++;
    }

    return *flag_id == 0;
}
