#include "town/scene/entry_flag_queries.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"
#include "town/scene/map_scene_data.h"

/* Applies the entry's flags and returns its town map reply; once F_engei_build and the entry flag are set, the
 * repeat reply. */
u8 *select_town_map_theater_build_response(SceneObjectSet *set, s32 unused, s32 selector) {
    u8 *selected_data;

    selected_data = update_entry_flags_and_get_response(town_map_theater_build_response_entries,
                                                        scene_dispatch_required_flags, set, selector);
    if (get_script_flag_mask(F_engei_build) != 0) {
        if (get_script_flag_mask(set->entry_flag) != 0) {
            selected_data = town_map_theater_build_repeat_response;
        }
    }
    return selected_data;
}
