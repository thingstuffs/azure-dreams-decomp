#include "town/scene/entry_flag_queries.h"
#include "town/scene/map_selfi_kenka_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"

/* Return the person's entry from the Selfi kenka responses, or the override response while F_selfy_dungeon_kenka_b is
 * set. */
u8 *select_kenka_override_data(SceneObjectSet *set, s32 unused, s32 person_id) {
    u8 *result;

    result = update_entry_flags_and_get_response(town_map_selfi_kenka_response_entries, scene_dispatch_required_flags,
                                                 set, person_id);
    if (get_script_flag_mask(F_selfy_dungeon_kenka_b) != 0) {
        return town_map_selfi_kenka_override_response;
    }
    return result;
}
