#include "common.h"
#include "shared/town_lookup_data.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/data.h"
#include "town/scene/weapon_shop_scene_data.h"


/* Looks up the weapon shop response, replaced by the level thirty one if the entry's clear flag is set; from floor 30
 * calls func_800179A0 first. */
u8 *lookup_entry_with_fallback_level_30(SceneObjectSet *set, s32 unused, s32 selection) {
    u8 *result;

    if (get_deepest_floor() >= 0x1E) {
        func_800179A0();
    }
    result = update_entry_flags_and_get_response(&level_30_fallback_entries, weapon_shop_required_entry_flags, set, selection);
    if (resolve_entry_flag(&level_30_fallback_entries, set, selection) != 0) {
        result = weapon_shop_level_thirty_fallback_response;
    }
    return result;
}
