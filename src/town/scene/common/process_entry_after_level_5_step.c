#include "town/scene/flags.h"
#include "common.h"
#include "town/scene.h"
#include "town/player.h"

/* Run the conditional handler for values of at least five, then process the inputs. */
s32 apply_flagged_choice_after_floor_5_step(SceneObjectSet *input_a, s32 input_b) {
    if (get_deepest_floor() >= 5) {
        func_80016A78();
    }
    return apply_choice_flag_if_entry_flagged(input_a, input_b);
}
