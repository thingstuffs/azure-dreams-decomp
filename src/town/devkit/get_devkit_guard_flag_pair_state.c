#include "common.h"
#include "town/devkit.h"
#include "town/devkit/shop_selection_data.h"
#include "town/scene.h"

/* Returns 2 when the shop advance guard flag is set and flag 0x1F9 is clear, else 0. The argument is not used. */
s32 get_devkit_guard_flag_pair_state(s32 unused_selection) {
    s32 result;

    result = SCENE_LIST_BY_ROW;
    if (test_indexed_flag(row_advance_guard_flag_id[0]) != 0) {
        result = (test_indexed_flag(DEVKIT_SHOP_STEP) == 0) * SCENE_LIST_OVERRIDE;
    }
    return result;
}
