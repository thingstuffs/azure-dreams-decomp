/* Apply development flag record actions and clear the flags in value pairs. */

#include "town/system.h"
#include "common.h"
#include "shared/object_flags.h"
#include "town/scene/flags.h"

#include "town/scene.h"
#include "town/scene/object.h"
#include "town/scene/position_entry.h"

/* Processes the selected record's pair and optional context action, then returns the record's value. */
void *process_flag_test_record(ScenePositionEntry *records, s16 *condition_ids, SceneObjectSet *set, s32 record_selector)
{
    s32 record_index = find_entry_index_or_assert(records, record_selector);
    FlagTestTargetPair16 *pairs = (FlagTestTargetPair16 *)set->flag_dependencies; /* this image stores source and target pairs at +0x14 */
    s16 selector = records[record_index].selector;

    copy_flag_state_to_target(pairs[selector].source_flag, pairs[selector].target_flag);
    if (condition_ids != 0 && check_all_flags_set(condition_ids) != 0) {
        set_object_bitmap_bit(set->entry_flag);
    }
    return records[record_index].result;
}

/* Pass each signed 16-bit value in the input pairs to clear_indexed_flag_unless_identifier in order. */
void clear_listed_flag_pairs(const FlagTestTargetPair16 *pairs, s32 pair_count)
{
    s32 i;

    for (i = 0; i < pair_count; i++) {
        clear_indexed_flag_unless_identifier(pairs[i].source_flag);
        clear_indexed_flag_unless_identifier(pairs[i].target_flag);
    }
}
