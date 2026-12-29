#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/money.h"


/* Adds 100 to the stored value, divides by 100, and caps the result at ten. */
s32 get_capped_money_hundreds_plus_one(void) {
    u32 hundreds;

    hundreds = (town_scene_root->town_state->town_money + 0x64U) / 100U;
    if ((s32)hundreds >= 0xB) {
        hundreds = 0xA;
    }
    return hundreds;
}
