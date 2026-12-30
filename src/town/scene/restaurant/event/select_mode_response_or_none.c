#include "shared/town_person_ids.h"
#include "town/scene/event_lookup_data.h"
#include "town/scene/event/restaurant_mode_data.h"
#include "common.h"
#include "town/scene/mode_data.h"
#include "town/scene.h"

/* Returns Patty's response for the current dispatch mode, or its fallback, and 0 for anyone else. */
#include "town/scene/restaurant/dispatch_by_scene_cell_code.h"

u8 *select_mode_response_or_none(s32 unused_arg_0, s32 unused_arg_1, s32 person_id, s32 unused_arg_3) {
    u8 *result = NULL;

    if (person_id == TOWN_PERSON_PATTY) {
        result =
            select_fallback_when_below_threshold(restaurant_mode_response_or_none_pointers[scene_dispatch_mode_index]);
    }
    return result;
}
