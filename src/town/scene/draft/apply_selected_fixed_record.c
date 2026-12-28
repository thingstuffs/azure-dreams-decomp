#include "town/scene/record_actions.h"
#include "town/scene/flags/fixed_record_data.h"
#include "common.h"
#include "town/scene.h"
#include "town/system.h"

/* Apply the selected record from the fixed tables to the context. */
void *apply_flag_test_from_fixed_tables(struct FlagPairObjectSet *set, s32 unused_index, s32 selector)
{
    /* Keep the fixed byte imports and their assembly symbol sizes. */
    void *record_data = flag_test_record_response_entries;
    void *condition_data = flag_test_record_required_flags;

    return copy_flag_pair_and_get_record_result(record_data, condition_data, set, selector);
}
