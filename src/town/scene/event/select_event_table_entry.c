#include "town/scene/event_lookup_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/state_data.h"
#include "shared/record_ptrs.h"
#include "town/scene/event.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town/scene/motion.h"
#include "town/scene.h"
#include "town/scene/event/cherrl_entry_positions.h"


/* Selects a table entry from flag 0xFCB or callback 4 and passes it to func_800182E4. */
void *select_event_table_entry(TownObjectSet *forwarded_first, s32 unused, s32 forwarded_last)
{
    s32 entry_index;

    if (get_script_flag_mask(F_cheriru_first_cheriru) != 0) {
        entry_index = 8;
    } else {
        entry_index = (town_scene_root->services->rand_sn(4) & 3) * 2;
    }
    return apply_entry_position(scene_event_entries_by_index + (entry_index * 8), &scene_state_dispatch_context, forwarded_first, forwarded_last);
}
