#include "modules/town_ovl_5ff1d0.h"
#include "town/scene.h"
#include "town/player.h"

/* Returns whether process_checked_entry accepts the entry; 0 until floor 20 has been reached. */
s32 process_entry_if_floor_20_reached(SceneObjectSet *check_value, s32 check_data) {
    s32 check_passed;

    check_passed = 0;
    if (get_deepest_floor() >= 0x14) {
        check_passed = process_checked_entry(check_value, check_data) != 0;
    }
    return check_passed;
}
