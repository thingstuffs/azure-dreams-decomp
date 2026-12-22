#include "town/scene.h"
#include "town/player.h"
#include "town/scene/flags.h"


/* Update the current script flag when the linked value passes the check. */
s32 process_entry_marking_flag_if_nonzero(TownObjectSet *set, s32 entry_index)
{
    if (get_town_state_count() != 0) {
        set_active_entry_script_flag();
    }
    return process_checked_entry(set, entry_index);
}
