#include "town/scene/record_actions.h"
#include "common.h"
#include "town/scene.h"
#include "town/system.h"


/* Apply the selected record from the fixed tables to the context. */
void apply_selected_fixed_record(void *context, s32 unused, void *selector)
{
    process_flag_test_record(D_800160B8, D_80016E3C, context, selector);
}
