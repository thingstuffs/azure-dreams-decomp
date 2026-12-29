#include "town/scene/flags.h"
#include "common.h"
#include "town/scene.h"
#include "town/player.h"
/* Run the optional pre-step when the guard passes, then the main step. */
s32 apply_flagged_choice_after_any_floor_step(SceneObjectSet *set, s32 entry_index)
{
    if (get_deepest_floor() != 0) {
        func_80016A78();
    }
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}

/* func_80016A78 is a linked copy of set_current_entry_script_flag, which takes no argument. */
