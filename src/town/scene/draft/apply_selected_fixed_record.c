#include "town/scene/record_actions.h"
#include "town/scene/flags/fixed_record_data.h"
#include "common.h"
#include "town/scene.h"
#include "town/system.h"

/* Copies the selected source flag's old state to its target, then sets the source. Sets the scene entry flag if all
 * required flags are set and returns the selected response. */
void *apply_flag_test_from_fixed_tables(struct FlagPairObjectSet *set, s32 unused_index, s32 selector)
{
    /* Keep the fixed byte imports and their assembly symbol sizes. */
    void *response_entries = flag_test_record_response_entries;
    void *required_flags = flag_test_record_required_flags;

    return copy_flag_pair_and_get_record_result(response_entries, required_flags, set, selector);
}
