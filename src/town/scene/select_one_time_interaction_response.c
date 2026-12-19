#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "town/scene/flags.h"

/* Selects an interaction response from a table, a progress flag, and a one-time response latch. */
void *select_one_time_interaction_response(TownObjectSet *object, s32 check_value, s32 selection)
{
    void *response_table;
    void *default_response;
    void *response;

    if (check_table_result_below_minus_47() != 0) {

        return &fur_shop_latched_below_threshold_response;
    }

    response_table = &fur_shop_latched_interaction_response_entries;
    default_response = apply_entry_position(response_table, &scene_override_context, object, selection);
    response = default_response;
    if (resolve_entry_flag(response_table, object, selection) != 0) {
        if (get_script_flag_mask(object->entry_flag) != 0) {

            response = &fur_shop_latched_entry_flag_set_response;
        } else {

            if (progress_entry_reset_word == 0) {

                progress_entry_reset_word = 1;
                response = &fur_shop_latched_first_response;
            } else {

                response = &fur_shop_latched_repeat_response;
            }
        }
    }
    return response;
}
