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
s32 fill_shop_slot_and_set_choice_flag(SceneObjectSet *owner, s32 slot_index)
{
    s32 value;

    scene_update_state = 3;
    if (get_script_flag_mask(F_veldil_dungeon_deatta) == 0) {
        return 1;
    }

    value = find_first_enabled_entry_id();
    if (value != 0) {
        owner->choices.rows[slot_index].spawn_entries = set_choice_callback_id_by_index(value);
    } else {
        owner->choices.rows[slot_index].spawn_entries = &shop_slot_fallback_spawn_entries;
    }

    scene_progress_event_entry->progress.shop_value = value;
    scene_choice_index = value;
    set_flag_from_indexed_entry(owner, slot_index);
    return 0;
}
