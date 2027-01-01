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
#include "shared/town_building_ids.h"
#include "town/scene/position_entries.h"

/* Keep the selected reply if the dependency's repeat flag is clear after the update.
 * On repeat, use the alternate reply if a slot already holds the gym. If no slot does,
 * set F_gym_build and return the gym reply. */
u8 *select_weapon_shop_response_and_flag_gym(SceneObjectSet *set, s32 unused, s32 selection) {
    u8 *response;
    u8 *result;

    response = update_entry_flags_and_get_response(weapon_shop_gym_build_response_entries,
                                                   weapon_shop_required_entry_flags, set, selection);
    result = response;
    if (resolve_entry_flag(weapon_shop_gym_build_response_entries, set, selection) != 0) {
        if (is_building_in_slot_first_byte(TOWN_BUILDING_GYM) != 0) {
            result = weapon_shop_gym_build_skipped_response;
        } else {
            set_script_flag_bit(F_gym_build);
            result = weapon_shop_gym_build_response;
        }
    }
    return result;
}
