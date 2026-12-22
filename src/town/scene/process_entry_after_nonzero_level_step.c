#include "town/scene/flags.h"
#include "common.h"
#include "town/scene.h"
#include "town/player.h"
/* Run the optional pre-step when the guard passes, then the main step. */
void process_entry_after_nonzero_level_step(TownObjectSet *target, s32 param)
{
    if (get_town_state_count() != 0) {
        func_80016A78();
    }
    process_checked_entry(target, param);
}

/* func_80016A78 is called with no argument on purpose, so it sees a value left over from earlier code. */
