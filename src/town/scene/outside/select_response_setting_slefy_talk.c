#include "script_symbols.h"
#include "common.h"
#include "shared/town_dispatch_object.h"
#include "town/player.h"
#include "town/player/script_flags.h"
#include "town/scene/position_entries.h"
#include "town/scene/entry_requests.h"
#include "town/scene.h"
#include "town/scene/flags.h"

#include "town/data.h"
#include "town/scene/map_entry_responses.h"

/* Return the override if the speaker's repeat flag is set after the update. Otherwise set F_slefy_all_talk_town and
 * return the speaker's square reply. */
u8 *select_response_setting_selfi_talk(struct SceneObjectSet *set, s32 unused, s32 entry_key) {
    u8 *result;

    result = update_entry_flags_and_get_response(town_map_selfi_talk_response_entries,
                                                 active_scene_dispatch_required_flags, set, entry_key);
    if (resolve_entry_flag(town_map_selfi_talk_response_entries, set, entry_key) != 0) {
        return town_map_square_flag_override_response;
    }
    set_script_flag_bit(F_slefy_all_talk_town);
    return result;
}
