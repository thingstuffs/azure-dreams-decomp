#include "town/scene/event_lookup_data.h"
#include "town/scene/event/restaurant_mode_data.h"
#include "common.h"
#include "town/scene/mode_data.h"
#include "town/scene.h"


/* Dispatch the current state entry when the event code is 8. */
#include "town/scene/global_mode_dispatch_g00734.h"

s32 select_mode_response_or_none(s32 unused_arg_0, s32 unused_arg_1, s32 event_code, s32 unused_arg_3) {
    s32 result = 0;

    if (event_code == 8) {
        result = select_fallback_when_below_threshold(restaurant_mode_response_or_none_pointers[scene_dispatch_mode_index]);
    }
    return result;
}
