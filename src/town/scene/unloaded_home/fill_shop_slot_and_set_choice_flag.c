#include "script_symbols.h"
#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene/choice_data.h"
#include "town/scene.h"
#include "town/scene/entry_requests.h"
#include "town/scene/object.h"
#include "town/player/state.h"
#include "town/scene/event/active_entry_data.h"
#include "town/data.h"


/* Once F_veldil_dungeon_deatta is set, fill the row from the first enabled entry, or the fallback, and set its flag;
 * return 1 while it is clear. */
s32 fill_shop_slot_and_set_choice_flag(SceneObjectSet *set, s32 slot_index)
{
    s32 entry_id;

    scene_update_state = HOME_UPDATE_VELDIL_CHOICE;
    if (get_script_flag_mask(F_veldil_dungeon_deatta) == 0) {
        return 1;
    }

    entry_id = find_first_enabled_entry_id();
    if (entry_id != 0) {
        set->choices.rows[slot_index].spawn_entries = set_choice_callback_id_by_index(entry_id);
    } else {
        set->choices.rows[slot_index].spawn_entries = shop_slot_fallback_spawn_entries;
    }

    scene_progress_event_entry->progress.shop_value = entry_id;
    scene_choice_index = entry_id;
    set_flag_from_indexed_entry(set, slot_index);
    return 0;
}
