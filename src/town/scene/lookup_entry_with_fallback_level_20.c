#include "common.h"
#include "shared/town_lookup_data.h"
#include "m2c_compat.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/data.h"

extern M2C_UNK D_80019BD1;

/* Look up an entry and return the fallback when its check succeeds. */
s32 *lookup_entry_with_fallback_level_20(TownObjectSet *entry_id, s32 unused, s32 context) {
    s32 *entry;

    if (get_town_state_count() >= 0x14) {
        func_800179A0();
    }
    entry = apply_entry_position(&level_20_fallback_entries, &weapon_shop_required_entry_flags, entry_id, context);
    if (resolve_entry_flag(&level_20_fallback_entries, entry_id, context) != 0) {
        entry = &D_80019BD1;
    }
    return entry;
}
