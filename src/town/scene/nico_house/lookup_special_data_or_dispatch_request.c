#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "town/scene/flags/low_id_required_data.h"
#include "town/scene/nico_house_scene_data.h"


/*
 * Calls apply_entry_position with the two local tables, request, and selector only when the selector has
 * no special data.
 */
void *lookup_special_data_or_dispatch_request(SceneObjectSet *request, s32 unused, s32 selector)
{
    u8 *special_data = get_special_data_for_low_value_id(selector);

    if (special_data == 0) {
        return apply_entry_position(nico_house_low_id_response_entries, nico_house_low_id_required_flags, request, selector);
    }
    return special_data;
}
