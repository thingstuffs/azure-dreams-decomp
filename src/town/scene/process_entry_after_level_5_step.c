#include "town/scene/flags.h"
#include "common.h"
#include "town/scene.h"
#include "town/player.h"

/* Run the conditional handler for values of at least five, then process the inputs. */
s32 process_entry_after_level_5_step(SceneObjectSet *input_a, s32 input_b) {
    if (get_deepest_floor() >= 5) {
        func_80016A78();
    }
    return process_checked_entry(input_a, input_b);
}
