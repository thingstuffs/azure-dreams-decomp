#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/player/state.h"
#include "town/scene.h"
#include "town/scene/flags.h"

/* Selects event response data, using progress-based dialogue overrides when the object's flag is set. */
void *select_event_response_with_flag_overrides(s32 object, s32 request, s32 context) {
    void *default_result;
    void *result;

    if (check_table_result_below_minus_47() != 0) {
        return &scene_result_fallback;
    }
    default_result = apply_entry_position(&fur_shop_flag_override_response_entries, &scene_override_context, object, context);
    result = default_result;
    if (resolve_entry_flag(&fur_shop_flag_override_response_entries, object, context) != 0) {
        if (get_script_flag_mask(((TownObjectSet *)object)->entry_flag) != 0) {
            result = select_response_by_town_state_count(object, request, context);
        } else {
            result = &fur_shop_unflagged_override_response;
        }
    }
    return result;
}
