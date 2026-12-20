#include "common.h"
#include "shared/town_lookup_data.h"
#include "m2c_compat.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/data.h"

extern M2C_UNK D_80019B97;

/* Retrieves a result and substitutes the fallback when the follow-up check succeeds. */
s32 *lookup_entry_with_fallback_level_10(TownObjectSet *key, s32 unused, s32 context) {
    s32 *result;

    if (get_town_state_count() >= 0xA) {
        func_800179A0();
    }
    result = apply_entry_position(&level_10_fallback_entries, &weapon_shop_required_entry_flags, key, context);
    if (resolve_entry_flag(&level_10_fallback_entries, key, context) != 0) {
        result = &D_80019B97;
    }
    return result;
}
