#include "town/data.h"
#include "common.h"
#include "town/scene/mode_data.h"
#include "town/scene.h"
#include "town/scene/restaurant_mode_responses.h"



/* Returns data selected by kind and the current global index. */
void *select_mode_response_by_kind(s32 unused_0, s32 unused_1, s32 data_kind) {
    void *data = 0;

    if (data_kind == 8) {
        data = select_fallback_when_below_threshold(restaurant_mode_response_pointers[scene_dispatch_mode_index]);
    } else if (data_kind == 6) {
        data = restaurant_kind_six_response;
    } else if (data_kind == 1) {
        if (scene_dispatch_mode_index != 3) {
            data = scene_selector_one_default_data;
        } else {
            data = scene_selector_one_mode_three_data;
        }
    }

    return data;
}
