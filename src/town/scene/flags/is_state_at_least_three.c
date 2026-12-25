#include "common.h"
#include "town/scene.h"
#include "town/scene/flags.h"

/* Returns 0 when the group of the object set equals the town state value and the state byte is below three, else 1. */
s32 is_state_at_least_three(struct TownObjectSet *set, s32 choice_index) {
    s32 less_than_three;

    if (match_input_low_bits_to_state(set) != 0) {
        less_than_three = get_state_record_byte() < 3;
        if (less_than_three != 0) {
            return 0;
        }
    }
    return 1;
}
