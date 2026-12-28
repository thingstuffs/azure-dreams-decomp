#include "town/scene.h"
#include "town/player.h"
#include "town/scene/flags.h"


/* Update the current script flag when the linked value passes the check. */
s32 apply_flagged_choice_marking_from_floor_5(SceneObjectSet *set, s32 entry_index)
{
    if (get_deepest_floor() >= 5) {
        mark_active_entry_script_flag();
    }
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
