#include "common.h"
#include "shared/town_lookup_data.h"
#include "m2c_compat.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/data.h"

extern M2C_UNK D_80019C79;

/* Resolve a selection and return the fallback entry when its check succeeds. */
s32 *lookup_entry_with_fallback_level_30(TownObjectSet *selection_id, s32 unused, s32 context) {
    s32 *result;

    if (get_town_state_count() >= 0x1E) {
        func_800179A0();
    }
    result = apply_entry_position(&level_30_fallback_entries, &weapon_shop_required_entry_flags, selection_id, context);
    if (resolve_entry_flag(&level_30_fallback_entries, selection_id, context) != 0) {
        result = &D_80019C79;
    }
    return result;
}
