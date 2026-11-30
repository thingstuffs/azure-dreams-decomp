#include "common.h"
#include "town/data.h"
#include "town/devkit.h"

extern DevkitFlagPair D_80701DCC[];
#include "town/shop/state.h"

/* Process both values in table pairs one through three. */
void clear_three_flag_pairs(void) {
    s32 pair_index;

    for (pair_index = 1; pair_index < 4; pair_index++) {
        clear_indexed_flag(D_80701DCC[pair_index].source);
        clear_indexed_flag(D_80701DCC[pair_index].target);
    }
}
