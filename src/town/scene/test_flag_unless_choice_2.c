#include "common.h"
#include "town/scene/choice_data.h"
#include "town/scene/indexed_values_data.h"
#include "town/scene.h"
#include "town/player/state.h"


/* Returns whether get_script_flag_mask accepts the flag of entry 2, skipping the test when scene_choice_index is 2. */
s32 test_flag_unless_choice_2(void) {
    s32 check_passed;

    check_passed = 0;
    if (scene_choice_index != 2) {
        check_passed = get_script_flag_mask(town_indexed_values[2].flag) != 0;
    }
    return check_passed;
}
