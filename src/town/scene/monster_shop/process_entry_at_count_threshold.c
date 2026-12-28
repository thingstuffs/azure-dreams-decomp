#include "modules/town_ovl_5ff1d0.h"
#include "town/player.h"
#include "town/scene.h"

/* Processes the row once floor 5 has been reached and returns whether that was accepted; before that returns 0. */
s32 process_entry_if_floor_5_reached(SceneObjectSet *check_value, s32 check_data) {
    s32 check_passed;

    check_passed = 0;
    if (get_deepest_floor() >= 5) {
        check_passed = apply_choice_flag_if_entry_flagged(check_value, check_data) != 0;
    }
    return check_passed;
}
