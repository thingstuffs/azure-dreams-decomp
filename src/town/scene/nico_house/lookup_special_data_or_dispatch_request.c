#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "town/scene/flags/low_id_required_data.h"
#include "town/scene/nico_house_scene_data.h"


/*
 * Calls update_entry_flags_and_get_response with the two local tables, request, and selector only when the selector has
 * no special data.
 */
void *get_high_anchor_or_nico_house_response(SceneObjectSet *request, s32 unused, s32 selector)
{
    u8 *special_data = get_nico_house_response_for_high_anchor(selector);

    if (special_data == 0) {
        return update_entry_flags_and_get_response(nico_house_low_id_response_entries, nico_house_low_id_required_flags, request, selector);
    }
    return special_data;
}
