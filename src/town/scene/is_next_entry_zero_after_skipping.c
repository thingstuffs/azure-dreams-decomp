/* Relinked copy of town/func_80878110 (func_80878110.c); retail differs only at relocation sites. */
#include "town/scene/entry_conditions.h"
#include "common.h"
#include "town/shop/state.h"
#include "town/scene.h"

typedef struct ListLink {
    u16 first;
    u16 next;
} ListLink;
extern ListLink D_00000F28[];

/* Skips entries accepted by test_linked_flag_80000c6c and checks whether the next entry is zero. */
s32 is_next_entry_zero_after_skipping(s32 list_index) {
    s16 *entry;

    entry = D_00000F20[D_00000F28[list_index].next];
    while (test_linked_flag_80000c6c(*entry) != 0) {
        entry += 1;
    }
    return *entry == 0;
}
