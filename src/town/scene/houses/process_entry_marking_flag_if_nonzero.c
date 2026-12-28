#include "town/scene.h"
#include "town/player.h"
#include "town/scene/flags.h"


/* Update the current script flag when the linked value passes the check. */
s32 apply_flagged_choice_marking_after_floor_reached(SceneObjectSet *set, s32 entry_index)
{
    if (get_deepest_floor() != 0) {
        set_active_entry_script_flag();
    }
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
