#include "town/scene/record_actions.h"
#include "town/scene/flags/fixed_record_data.h"
#include "common.h"
#include "town/scene.h"
#include "town/system.h"

/* Apply the selected record from the fixed tables to the context. */
void *apply_selected_fixed_record(struct SceneObjectSet *set, s32 unused_index, s32 selector)
{
    /* Keep the fixed byte imports and their assembly symbol sizes. */
    void *record_data = flag_test_record_response_entries;
    void *condition_data = flag_test_record_required_flags;

    return process_flag_test_record(record_data, condition_data, set, selector);
}
