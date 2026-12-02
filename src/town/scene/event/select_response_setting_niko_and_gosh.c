#include "script_symbols.h"
#include "common.h"
#include "shared/town_dispatch_object.h"
#include "m2c_compat.h"
#include "town/player.h"
#include "town/player/script_flags.h"
#include "town/scene/position_entries.h"
#include "town/scene/event.h"
#include "town/scene.h"

extern ScenePositionEntry town_map_nico_ghosh_response_entries;

/*
 * Sets F_05_niko_and_gosh and applies town_map_nico_ghosh_response_entries entry positions using
 * active_scene_dispatch_context and the supplied dispatch arguments.
 */
void select_response_setting_nico_and_ghosh(TownObjectSet *dispatch_value, s32 unused, s32 dispatch_context) {
    set_script_flag_bit(F_05_niko_and_gosh);
    apply_entry_position(&town_map_nico_ghosh_response_entries, active_scene_dispatch_context, dispatch_value, dispatch_context);
}
