#include "common.h"
#include "town/data.h"
#include "town/shop/state.h"
#include "town/devkit.h"

extern DevkitFlagPair D_80701DCC[];

/* Copy the entry's source flag into its target flag, then set the source flag. */
void propagate_indexed_flag_pair(s32 entry_index) {
    if (test_indexed_flag(D_80701DCC[entry_index].source) != 0) {
        set_indexed_flag(D_80701DCC[entry_index].target);
    } else {
        clear_indexed_flag(D_80701DCC[entry_index].target);
    }
    set_indexed_flag(D_80701DCC[entry_index].source);
}
