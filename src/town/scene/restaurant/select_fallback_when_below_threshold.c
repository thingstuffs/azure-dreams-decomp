#include "common.h"
#include "town/scene/record_queries.h"
#include "town/scene/restaurant_mode_responses.h"
#include "town/scene.h"

/* Gives the script of the fallback response when the input check is below -47, else the one that was asked for. */
u8 *select_fallback_when_below_threshold(u8 *script) {
    u8 *selected_ptr;

    selected_ptr = script;
    if (get_scene_anchor_z() < -0x2F) {
        selected_ptr = restaurant_below_threshold_fallback_response;
    }
    return selected_ptr;
}
