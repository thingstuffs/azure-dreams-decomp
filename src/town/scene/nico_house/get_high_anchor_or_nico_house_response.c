#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "town/scene/flags/low_id_required_data.h"
#include "town/scene/nico_house_scene_data.h"
#include "town/scene/position_entries.h"

/* Return the special Nico house response for IDs 11 or 28 when the player's Z is below -47. Otherwise pass the local
 * tables, request and selector to update_entry_flags_and_get_response.
 */
u8 *get_high_anchor_or_nico_house_response(SceneObjectSet *request, s32 unused, s32 selector) {
    u8 *special_data = get_nico_house_response_for_high_anchor(selector);

    if (special_data == NULL) {
        return update_entry_flags_and_get_response(nico_house_low_id_response_entries, nico_house_low_id_required_flags,
                                                   request, selector);
    }
    return special_data;
}
