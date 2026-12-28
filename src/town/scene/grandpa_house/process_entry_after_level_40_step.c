#include "town/scene/flags.h"
#include "common.h"
#include "town/scene.h"
#include "town/player.h"

/* Calls func_800178D0 if floor 40 has been reached, then returns what apply_choice_flag_if_entry_flagged does for the row. */
s32 apply_flagged_choice_after_floor_40_step(SceneObjectSet *first_value, s32 second_value, s32 unused_value) {
    if (get_deepest_floor() >= 40) {
        func_800178D0();
    }
    return apply_choice_flag_if_entry_flagged(first_value, second_value);
}
