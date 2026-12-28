#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "town/scene/flags.h"

/* Selects an interaction response from a table, a progress flag, and a one-time response latch. */
void *select_one_time_interaction_response(SceneObjectSet *set, s32 check_value, s32 selection)
{
    void *response_table;
    void *default_response;
    void *response;

    if (check_table_result_below_minus_47() != 0) {

        return &fur_shop_latched_below_threshold_response;
    }

    response_table = &fur_shop_latched_interaction_response_entries;
    default_response = update_entry_flags_and_get_response(response_table, fur_shop_override_required_flags, set, selection);
    response = default_response;
    if (resolve_entry_flag(response_table, set, selection) != 0) {
        if (get_script_flag_mask(set->entry_flag) != 0) {

            response = &fur_shop_latched_entry_flag_set_response;
        } else {

            if (fur_shop_first_response_used == 0) {

                fur_shop_first_response_used = 1;
                response = &fur_shop_latched_first_response;
            } else {

                response = &fur_shop_latched_repeat_response;
            }
        }
    }
    return response;
}
