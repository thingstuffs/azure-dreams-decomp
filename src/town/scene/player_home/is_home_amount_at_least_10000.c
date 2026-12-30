#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/money.h"

/* Return whether the unsigned town state field unk_2D68 is at least 10,000. */
s32 is_home_amount_at_least_10000(void) {
    return town_scene_root->town_state->unk_2D68 >= 0x2710U;
}
