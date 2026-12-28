#include "script_symbols.h"
#include "common.h"
#include "shared/town_dispatch_object.h"
#include "town/player.h"
#include "town/player/script_flags.h"
#include "town/scene/position_entries.h"
#include "town/scene/event.h"
#include "town/scene.h"
#include "town/scene/map_entry_responses.h"


/*
 * Sets F_05_niko_and_gosh and applies town_map_nico_ghosh_response_entries entry positions using
 * active_scene_dispatch_required_flags and the supplied dispatch arguments.
 */
void *select_response_setting_nico_and_ghosh(SceneObjectSet *dispatch_value, s32 unused, s32 dispatch_context) {
    set_script_flag_bit(F_05_niko_and_gosh);
    return update_entry_flags_and_get_response(&town_map_nico_ghosh_response_entries, active_scene_dispatch_required_flags, dispatch_value, dispatch_context);
}
