#include "common.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

/* Asks twice whether the group of the object set equals the town state value. */
s32 match_request_input_to_state(TownObjectSet *set) {
    if (match_input_low_bits_to_state(set) == 0) {
        return 0;
    }
    return match_input_low_bits_to_state(set);
}
