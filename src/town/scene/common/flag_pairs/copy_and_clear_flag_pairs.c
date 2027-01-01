/* Apply development flag record actions and clear the flags in value pairs. */

#include "town/system.h"
#include "common.h"
#include "shared/object_flags.h"
#include "town/scene/flags.h"

#include "town/scene.h"
#include "town/scene/object.h"
#include "town/scene/position_entry.h"

/* Copies the record's source flag to its target, sets the set's entry flag if all condition flags are set, and
 * returns the record's result. */
u8 *copy_flag_pair_and_get_record_result(ScenePositionEntry *records, s16 *condition_ids, FlagPairObjectSet *set,
                                         s32 record_selector) {
    s32 record_index = find_entry_index_or_assert(records, record_selector);
    FlagTestTargetPair16 *pairs = set->flag_pairs;
    s16 selector = records[record_index].flag_row_index;

    copy_flag_state_to_target(pairs[selector].source_flag, pairs[selector].target_flag);
    if (condition_ids != NULL && check_all_flags_set(condition_ids) != 0) {
        set_event_flag_bit(set->entry_flag);
    }
    return records[record_index].response;
}

/* Pass each signed 16-bit value in the input pairs to clear_event_flag_unless_flag_one in order. */
void clear_listed_flag_pairs(const FlagTestTargetPair16 *pairs, s32 pair_count) {
    s32 i;

    for (i = 0; i < pair_count; i++) {
        clear_event_flag_unless_flag_one(pairs[i].source_flag);
        clear_event_flag_unless_flag_one(pairs[i].target_flag);
    }
}
