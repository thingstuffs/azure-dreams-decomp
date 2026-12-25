#include "common.h"
#include "town/scene.h"
#include "town/scene/flags.h"

/* Returns 0 when the group of the object set equals the town state value and the state byte is below two, else 1. */
s32 is_state_at_least_two(struct TownObjectSet *set, s32 choice_index) {
    s32 below_two;

    if (match_input_low_bits_to_state(set) != 0) {
        below_two = get_state_record_byte() < 2;
        if (below_two != 0) {
            return 0;
        }
    }
    return 1;
}
