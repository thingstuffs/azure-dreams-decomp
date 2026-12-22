#include "town/scene/record_queries.h"
#include "town/scene/shop_gym_entries.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town.h"
#include "town/data.h"


/* Look up the slot's record; when it is already claimed, substitute one of two fixed records. */
s32 *lookup_slot_record_with_substitute(TownObjectSet *set, s32 unused, s32 selection) {
    s32 *record;
    s32 *result;

    record = apply_entry_position(&weapon_shop_gym_build_response_entries, &weapon_shop_required_entry_flags, set, selection);
    result = record;
    if (resolve_entry_flag(&weapon_shop_gym_build_response_entries, set, selection) != 0) {
        if (town_pair_table_has_first(8) != 0) {
            result = &weapon_shop_gym_build_skipped_response;
        } else {
            set_script_flag_bit(F_gym_build);
            result = &weapon_shop_gym_build_response;
        }
    }
    return result;
}
