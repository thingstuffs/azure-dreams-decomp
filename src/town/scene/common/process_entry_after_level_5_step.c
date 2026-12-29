#include "town/scene/flags.h"
#include "common.h"
#include "town/scene.h"
#include "town/player.h"

/* Call func_80016A78 if the deepest floor reached is at least five, then try to apply the choice flag for the entry
 * regardless of floor. */
s32 apply_flagged_choice_after_floor_5_step(SceneObjectSet *set, s32 entry_index) {
    if (get_deepest_floor() >= 5) {
        func_80016A78();
    }
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
