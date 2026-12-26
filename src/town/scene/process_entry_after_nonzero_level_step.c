#include "town/scene/flags.h"
#include "common.h"
#include "town/scene.h"
#include "town/player.h"
/* Run the optional pre-step when the guard passes, then the main step. */
s32 process_entry_after_nonzero_level_step(SceneObjectSet *set, s32 entry_index)
{
    if (get_deepest_floor() != 0) {
        func_80016A78();
    }
    return process_checked_entry(set, entry_index);
}

/* func_80016A78 is called with no argument on purpose, so it sees a value left over from earlier code. */
