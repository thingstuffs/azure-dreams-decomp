#include "town/scene/flags.h"
#include "common.h"
#include "town/scene.h"
#include "town/player.h"

/* Runs func_800178D0 when get_deepest_floor is at least 40, then forwards both values to func_80017978. */
s32 process_entry_after_level_40_step(SceneObjectSet *first_value, s32 second_value, s32 unused_value) {
    if (get_deepest_floor() >= 40) {
        func_800178D0();
    }
    return process_checked_entry(first_value, second_value);
}
