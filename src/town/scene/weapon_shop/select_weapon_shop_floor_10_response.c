#include "common.h"
#include "shared/town_lookup_data.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/data.h"
#include "town/scene/weapon_shop_scene_data.h"
#include "town/scene/position_entries.h"

/* Chooses the weapon shop's reply: the level ten fallback once the entry's repeat flag is set. From deepest floor 10
 * on it sets the current entry's script flag first. */
u8 *select_weapon_shop_floor_10_response(SceneObjectSet *set, s32 unused, s32 selection) {
    u8 *result;

    if (get_deepest_floor() >= 0xA) {
        set_current_entry_script_flag();
    }
    result = update_entry_flags_and_get_response(level_10_fallback_entries, weapon_shop_required_entry_flags, set,
                                                 selection);
    if (resolve_entry_flag(level_10_fallback_entries, set, selection) != 0) {
        result = weapon_shop_level_ten_fallback_response;
    }
    return result;
}
