#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene/object.h"
#include "town/player/state.h"
#include "town/scene/flags.h"
#include "town/scene.h"

/* Selects an object's response from a lookup table, its checked status, and its stored flag ID. */
void *select_object_response_by_status(SceneObjectSet *set, s32 check_mode, s32 selection) {
    s32 *data_table;
    void *result;
    s32 status_or_base;

    status_or_base = check_table_result_below_minus_47();
    if (status_or_base != 0) {
        if (get_script_flag_mask(set->entry_flag) == 0) {
            return &fur_shop_below_threshold_response;
        }
    }

    data_table = &fur_shop_entry_flag_response_entries;
    result = update_entry_flags_and_get_response(data_table, fur_shop_override_required_flags, set, selection);
    if (resolve_entry_flag(data_table, set, selection) != 0) {
        status_or_base = get_script_flag_mask(set->entry_flag);
        if (status_or_base == 0) {
            result = &fur_shop_entry_flag_clear_response;
        } else {
            result = &fur_shop_entry_flag_set_response;
        }
    }
    return result;
}
