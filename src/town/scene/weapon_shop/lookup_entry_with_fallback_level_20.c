#include "common.h"
#include "shared/town_lookup_data.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/data.h"
#include "town/scene/weapon_shop_scene_data.h"
#include "town/scene/position_entries.h"

/* Return the weapon shop response, or the level 20 fallback when the entry's flag is set. */
u8 *select_response_with_level_20_fallback(SceneObjectSet *set, s32 unused, s32 selection) {
    u8 *entry;

    if (get_deepest_floor() >= 0x14) {
        set_current_entry_script_flag();
    }
    entry = update_entry_flags_and_get_response(level_20_fallback_entries, weapon_shop_required_entry_flags, set,
                                                selection);
    if (resolve_entry_flag(level_20_fallback_entries, set, selection) != 0) {
        entry = weapon_shop_level_twenty_fallback_response;
    }
    return entry;
}
