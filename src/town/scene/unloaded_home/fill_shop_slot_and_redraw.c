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


/* Shop slot fill: take the next entry (or the default record) into slot arg1 and redraw. */
s32 fill_shop_slot_and_redraw(SceneObjectSet *owner, s32 slot_index)
{
    s32 value;

    scene_update_state = 3;
    if (get_script_flag_mask(F_veldil_dungeon_deatta) == 0) {
        return 1;
    }

    value = find_first_enabled_entry_id();
    if (value != 0) {
        owner->choices.rows[slot_index].value = copy_indexed_entry_value(value);
    } else {
        owner->choices.rows[slot_index].value = &shop_slot_fallback_spawn_entries;
    }

    scene_progress_event_entry->progress.shop_value = value;
    scene_choice_index = value;
    set_flag_from_indexed_entry(owner, slot_index);
    return 0;
}
