#include "common.h"
#include "shared/item_ids.h"
#include "town/shop/resource_entry_initialization_g01156.h"
#include "town.h"
#include "town/shop/storage_page.h"
#include "town/shop.h"

/* Move the selected item and return 0. A full destination gives 2 in preset 0 or 1 otherwise. An empty source gives
 * 4 and a familiar in preset 0 gives 3. */
s32 move_item_to_list(ItemMenuInputObject *menu) {
    DungeonItemEntry *new_item;
    s32 dest_capacity;
    s32 source_index;
    s32 remove_index;
    s32 result;
    DungeonItemEntry **dest_slot;
    DungeonItemEntry *selected_item;

    dest_capacity = get_item_list_capacity(menu->destination_index);
    if (menu->groups[menu->destination_index].count >= dest_capacity) {
        result = 1;
        if (menu->preset == 0) {
            result = 2;
        }
    } else {
        source_index = menu->source_index;
        if (menu->groups[source_index].count == 0) {
            result = 4;
        } else {
            selected_item = menu->lists[source_index][menu->groups[source_index].position];
            if (menu->preset == 0 && selected_item->kind == ITEM_KIND_FAMILIAR) {
                result = 3;
            } else {
                dest_slot = menu->lists[menu->destination_index]
                    + count_nonzero_entries(menu->lists[menu->destination_index]);
                new_item = find_unused_pool_slot(menu->lists[menu->destination_index],
                    menu->destination_index, dest_capacity);
                *new_item = *selected_item;
                dest_slot[0] = new_item;
                dest_slot[1] = 0;
                remove_index = menu->source_index;
                remove_selected_entry_from_list(menu->lists[remove_index], menu->groups[remove_index].position);
                menu->groups[menu->source_index].count--;
                set_group_last_page_index(&menu->groups[menu->source_index]);
                menu->groups[menu->destination_index].count++;
                set_group_last_page_index(&menu->groups[menu->destination_index]);
                result = 0;
            }
        }
    }
    return result;
}
