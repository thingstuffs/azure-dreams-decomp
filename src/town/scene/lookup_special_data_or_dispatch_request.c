#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "town/scene/flags/low_id_required_data.h"

extern u8 D_800189EC[];

/*
 * Calls apply_entry_position with the two local tables, request, and selector only when the selector has
 * no special data.
 */
s32 lookup_special_data_or_dispatch_request(TownObjectSet *request, s32 unused, s32 selector)
{
    s32 *special_data = get_special_data_for_low_value_id(selector);

    if (special_data == 0) {
        return apply_entry_position(D_800189EC, nico_house_low_id_required_flags, request, selector);
    }
    /* The choice action returns a script address as a word, like apply_entry_position. */
    return (s32)special_data;
}
