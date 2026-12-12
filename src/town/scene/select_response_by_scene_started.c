#include "town/scene/map_entry_responses.h"
#include "town/scene/record_queries.h"
#include "common.h"
#include "shared/town_dispatch_object.h"
#include "town/scene/motion.h"
#include "town/scene.h"

extern s32 scene_dispatch_started[];

/* Dispatch a code using the active table, with special handling for code 0x3E. */
void select_response_by_scene_started(s32 value, s32 special_value, s32 code) {
    s32 *active_table;

    if (scene_dispatch_started[0] != 0) {
        active_table = scene_started_dispatch_responses;
    } else {
        active_table = scene_pre_dispatch_responses;
    }
    if ((u32)(code - 0x40) < 3U) {
        scene_dispatch_started[0] = 1;
    }
    if (code != 0x3E) {
        apply_entry_position(active_table, active_scene_dispatch_context, value, code);
    } else {
        select_data_for_pad82_flag(value, special_value, 0x3E);
    }
}
