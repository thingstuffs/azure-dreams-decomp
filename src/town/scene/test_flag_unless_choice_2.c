#include "common.h"
#include "town/scene/choice_data.h"
#include "town/scene.h"
#include "town/player/state.h"

extern s16 D_8001648C;

/* Returns whether get_script_flag_mask accepts D_8001648C, skipping the test when scene_choice_index is 2. */
s32 test_flag_unless_choice_2(void) {
    s32 check_passed;

    check_passed = 0;
    if (scene_choice_index != 2) {
        check_passed = get_script_flag_mask(D_8001648C) != 0;
    }
    return check_passed;
}
