#include "common.h"
#include "town/data.h"
#include "town/shop/state.h"
#include "town/devkit.h"


/* Copy the entry's source flag into its target flag, then set the source flag. */
void propagate_indexed_flag_pair(s32 entry_index) {
    if (test_indexed_flag(devkit_shop_flag_pairs[entry_index].source) != 0) {
        set_indexed_flag(devkit_shop_flag_pairs[entry_index].target);
    } else {
        clear_indexed_flag(devkit_shop_flag_pairs[entry_index].target);
    }
    set_indexed_flag(devkit_shop_flag_pairs[entry_index].source);
}
