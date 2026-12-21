/* Relinked copy of town/func_80878110 (func_80878110.c); retail differs only at relocation sites. */
#include "town/shop/state.h"
#include "town/scene/flag_list.h"
#include "town/scene/entry_conditions.h"
#include "common.h"
#include "town/scene.h"
#include "town/data.h"

extern DevkitShopFlagLink D_00000DB4[];

/* Skips entries accepted by func_80000BE4 and checks whether the next entry is zero. */
s32 is_next_entry_zero_after_skipping_b(s32 list_index) {
    s16 *entry;

    entry = scene_flag_list_pointers_b[D_00000DB4[list_index].next];
    while (func_80000BE4(*entry) != 0) {
        entry += 1;
    }
    return *entry == 0;
}
