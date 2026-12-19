/* Apply development flag record actions and clear the flags in value pairs. */

#include "town/system.h"
#include "common.h"
#include "shared/object_flags.h"
#include "town/scene/flags.h"

#include "town/scene.h"
#include "town/scene/object.h"
#include "town/scene/position_entry.h"

/* Processes the selected record's pair and optional context action, then returns the record's value. */
void *process_flag_test_record(ScenePositionEntry *records, s16 *condition_ids, TownObjectSet *context, s32 record_selector)
{
    s32 record_index;
    FlagTestTargetPair16 *pairs;
    s16 selector;
    s16 source;
    s16 target;

    record_index = find_entry_index_or_assert(records, record_selector);
    /* This image stores source and target pairs at +14, four bytes per selector. */
    pairs = (FlagTestTargetPair16 *)context->flag_dependencies;
    selector = records[record_index].selector;
    source = pairs[selector].source_flag;
    target = pairs[selector].target_flag;
    copy_flag_state_to_target(source, target);
    if (condition_ids != 0 && check_all_flags_set(condition_ids) != 0) {
        set_object_bitmap_bit(context->entry_flag);
    }
    return records[record_index].result;
}

/* Pass each signed 16-bit value in the input pairs to clear_indexed_flag_unless_identifier in order. */
void clear_listed_flag_pairs(s16 *value_pairs, s32 pair_count)
{
    s32 frame_pad[2];
    s32 pair_index;
    s16 *current_pair;

    pair_index = 0;
    if (pair_count > 0) {
        current_pair = value_pairs;
        do {
            clear_indexed_flag_unless_identifier(current_pair[0]);
            pair_index++;
            clear_indexed_flag_unless_identifier(current_pair[1]);
            current_pair += 2;
        } while (pair_index < pair_count);
    }
}
