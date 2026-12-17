#include "town/scene/entry_flag_queries.h"
#include "town/scene/map_selfi_kenka_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"



/* Return the dispatch result, overriding it when the 0x1390 check succeeds. */
u8 *select_kenka_override_data(TownObjectSet *dispatch_arg, s32 unused, s32 dispatch_option) {
    u8 *result;
    TownObjectSet *first_arg = dispatch_arg;
    s32 fourth_arg = dispatch_option;


    result = apply_entry_position(&town_map_selfi_kenka_response_entries, scene_dispatch_context, first_arg, fourth_arg);
    if (get_script_flag_mask(F_selfy_dungeon_kenka_b) != 0) {
        return town_map_selfi_kenka_override_response;
    }
    return result;
}
