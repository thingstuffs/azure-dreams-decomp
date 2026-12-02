#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene.h"
#include "town/scene/flags.h"

/* Checks the input, then selects the mode-9 response with a state fallback or a fixed response. */
s32 select_mode_nine_lookup(s32 input, s32 context, s32 mode) {
    s32 result;

    if (check_table_result_below_minus_47() != 0) {
        return (s32)&scene_result_fallback;
    }
    if (mode == 9) {
        set_fur_love_flag();
        result = apply_entry_position(&fur_shop_fur_love_response_entries, &scene_response_context, input, 9);
        if (resolve_entry_flag(&fur_shop_fur_love_response_entries, input, 9) != 0) {
            result = select_response_by_town_state_count(input, context, 9);
        }
    } else {
        result = (s32)&fur_shop_non_love_mode_response;
    }
    return result;
}
