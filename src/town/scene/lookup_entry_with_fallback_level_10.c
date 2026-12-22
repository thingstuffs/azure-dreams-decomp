#include "common.h"
#include "shared/town_lookup_data.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/data.h"
#include "town/scene/weapon_shop_scene_data.h"


/* Retrieves a result and substitutes the fallback when the follow-up check succeeds. */
u8 *lookup_entry_with_fallback_level_10(TownObjectSet *set, s32 unused, s32 selection) {
    u8 *result;

    if (get_town_state_count() >= 0xA) {
        func_800179A0();
    }
    result = apply_entry_position(&level_10_fallback_entries, &weapon_shop_required_entry_flags, set, selection);
    if (resolve_entry_flag(&level_10_fallback_entries, set, selection) != 0) {
        result = weapon_shop_level_ten_fallback_response;
    }
    return result;
}
