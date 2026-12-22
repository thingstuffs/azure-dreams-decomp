#include "common.h"
#include "shared/town_lookup_data.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/data.h"
#include "town/scene/weapon_shop_scene_data.h"


/* Look up an entry and return the fallback when its check succeeds. */
u8 *lookup_entry_with_fallback_level_20(TownObjectSet *set, s32 unused, s32 selection) {
    u8 *entry;

    if (get_town_state_count() >= 0x14) {
        func_800179A0();
    }
    entry = apply_entry_position(&level_20_fallback_entries, &weapon_shop_required_entry_flags, set, selection);
    if (resolve_entry_flag(&level_20_fallback_entries, set, selection) != 0) {
        entry = weapon_shop_level_twenty_fallback_response;
    }
    return entry;
}
