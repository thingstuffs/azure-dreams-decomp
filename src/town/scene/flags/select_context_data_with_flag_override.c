#include "town/scene/entry_flag_queries.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"
#include "town/scene/map_scene_data.h"


/* Selects context data and overrides it when both event flags are set. */
u8 *select_context_data_with_flag_override(TownObjectSet *context, s32 unused, s32 selector) {
    u8 *selected_data;

    selected_data = apply_entry_position(D_8001BDB4, scene_dispatch_context, context, selector);
    if (get_script_flag_mask(F_engei_build) != 0) {
        if (get_script_flag_mask(context->entry_flag) != 0) {
            selected_data = D_8001E20F;
        }
    }
    return selected_data;
}
