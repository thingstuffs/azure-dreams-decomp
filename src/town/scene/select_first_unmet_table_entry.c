/* The same code as func_80878260, linked at another address. */
#include "town/shop/state.h"
#include "common.h"
#include "town/scene.h"
#include "town/shop.h"
#include "town/data.h"
#include "town/scene/flag_list.h"


/* Select the first table entry whose value check returns zero; returns the selection's result. */
s32 select_first_unmet_table_entry(void) {
    s32 index = 0;
    s32 offset = 0;

    while (func_80000BE4(scene_flag_links[index].first) != 0) {
        offset += 4;
        index += 1;
    }
    return advance_shop_entry_index_107(index);
}
