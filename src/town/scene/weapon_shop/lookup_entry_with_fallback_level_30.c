#include "common.h"
#include "shared/town_lookup_data.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/data.h"
#include "town/scene/weapon_shop_scene_data.h"
#include "town/scene/position_entries.h"

/* From deepest floor 30, call set_current_entry_script_flag first. Look up the response and substitute the level 30
 * fallback if the repeat flag is set. */
u8 *select_response_with_level_30_fallback(SceneObjectSet *set, s32 unused, s32 selection) {
    u8 *result;

    if (get_deepest_floor() >= 0x1E) {
        set_current_entry_script_flag();
    }
    result = update_entry_flags_and_get_response(level_30_fallback_entries, weapon_shop_required_entry_flags, set,
                                                 selection);
    if (resolve_entry_flag(level_30_fallback_entries, set, selection) != 0) {
        result = weapon_shop_level_thirty_fallback_response;
    }
    return result;
}
