#include "common.h"
#include "shared/item_ids.h"
#include "town/menu/storage/item_transfer_menu.h"
#include "town.h"
#include "town/shop/storage_page.h"
#include "town/shop.h"

/* Move the selected item and return 0. A full destination gives 2 in preset 0 or 1 otherwise. An empty source gives
 * 4 and a familiar in preset 0 gives 3. */
s32 move_item_to_list(ItemMenuInputObject *menu) {
    DungeonItemEntry *new_item;
    s32 dest_capacity;
    s32 source_index;
    s32 source_group;
    s32 move_status;
    DungeonItemEntry **dest_slot;
    DungeonItemEntry *selected_item;

    dest_capacity = get_item_list_capacity(menu->destination_index);
    if (menu->groups[menu->destination_index].count >= dest_capacity) {
        move_status = 1;
        if (menu->preset == 0) {
            move_status = 2;
        }
    } else {
        source_index = menu->source_index;
        if (menu->groups[source_index].count == 0) {
            move_status = 4;
        } else {
            selected_item = menu->lists[source_index][menu->groups[source_index].position];
            if (menu->preset == 0 && selected_item->kind == ITEM_KIND_FAMILIAR) {
                move_status = 3;
            } else {
                dest_slot = menu->lists[menu->destination_index] +
                            count_nonzero_entries(menu->lists[menu->destination_index]);
                new_item = find_unused_pool_slot(menu->lists[menu->destination_index],
                                                 menu->destination_index, dest_capacity);
                *new_item = *selected_item;
                dest_slot[0] = new_item;
                dest_slot[1] = NULL;
                source_group = menu->source_index;
                remove_selected_entry_from_list(menu->lists[source_group], menu->groups[source_group].position);
                menu->groups[menu->source_index].count--;
                set_group_last_page_index(&menu->groups[menu->source_index]);
                menu->groups[menu->destination_index].count++;
                set_group_last_page_index(&menu->groups[menu->destination_index]);
                move_status = 0;
            }
        }
    }
    return move_status;
}
