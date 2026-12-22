#include "common.h"
#include "shared/town_lookup_data.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/data.h"
#include "town/scene/weapon_shop_scene_data.h"


/* Resolve a selection and return the fallback entry when its check succeeds. */
u8 *lookup_entry_with_fallback_level_30(TownObjectSet *set, s32 unused, s32 selection) {
    u8 *result;

    if (get_town_state_count() >= 0x1E) {
        func_800179A0();
    }
    result = apply_entry_position(&level_30_fallback_entries, &weapon_shop_required_entry_flags, set, selection);
    if (resolve_entry_flag(&level_30_fallback_entries, set, selection) != 0) {
        result = weapon_shop_level_thirty_fallback_response;
    }
    return result;
}
