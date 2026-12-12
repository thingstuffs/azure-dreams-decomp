#include "town/scene/record_actions.h"
#include "common.h"
#include "town/scene.h"
#include "town/system.h"

/* Apply the selected record from the fixed tables to the context. */
void apply_selected_fixed_record(struct TownObjectSet *context, s32 unused, s32 selector)
{
    /* Keep the fixed byte imports and their assembly symbol sizes. */
    void *record_data = D_800160B8;
    void *condition_data = D_80016E3C;

    process_flag_test_record(record_data, condition_data, context, selector);
}
