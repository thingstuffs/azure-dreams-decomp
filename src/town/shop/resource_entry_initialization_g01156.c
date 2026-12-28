/* Resource entry initialization g01156. */
#include "shared/object_node.h"
#include "town/shop/resource_entry_initialization_g01156.h"
#include "shared/object_flags.h"
#include "town/shop.h"
#include "engine/resource.h"
#include "shared/game_state.h"

/* Collect pointers to enabled entries and terminate the list with 0. */
void collect_storage_item_pointers(DungeonItemEntry **entries, s32 entry_count) {
    DungeonItemEntry **output;
    DungeonItemEntry *storage;
    s32 entry_index;

    output = entries;
    entry_index = 0;
    if (entry_count > 0) {
        storage = GAME_STATE->storage_items;
        do {
            if (storage[entry_index].kind != 0) {
                *output = &storage[entry_index];
                output += 1;
            }
            entry_index += 1;
        } while (entry_index < entry_count);
    }
    *output = 0;
}

/* Count the item pointers before the list terminator. */
s32 count_nonzero_entries(DungeonItemEntry **entries) {
    s32 count = 0;

    while (entries[count] != 0) {
        count++;
    }
    return count;
}

/* Allocates the storage item list, fills it up to the selected capacity and counts its entries; returns the list, or
 * null. */
DungeonItemEntry **allocate_item_pointer_list(ItemMenuInputObject *menu) {
    DungeonItemEntry **resourceHandle;
    s32 resourceConfig;

    resourceHandle = allocate_node_body(0x100);
    menu->lists[1] = resourceHandle;
    if (resourceHandle != 0) {
        resourceConfig = get_storage_capacity_by_home_rank();
        menu->storage_capacity = resourceConfig;
        collect_storage_item_pointers(menu->lists[1], resourceConfig);
        menu->groups[1].entry_count = count_nonzero_entries(menu->lists[1]);
        set_group_last_page_index(&menu->groups[1]);
    }
    return menu->lists[1];
}

/* Copies the listed items back into the storage, up to the first empty entry, and clears the rest of the slots that
 * the player's home offers. */
void write_back_item_table(ItemMenuInputObject *menu) {
    DungeonItemEntry values[64];
    DungeonItemEntry *item;
    s32 i;

    if (menu->lists[1] != 0) {
        for (i = 0; i < menu->storage_capacity; i++) {
            item = menu->lists[1][i];
            if (item == 0) {
                break;
            }
            values[i] = *item;
        }
        for (i = 0; i < menu->storage_capacity; i++) {
            if (menu->lists[1][i] == 0) {
                break;
            }
            GAME_STATE->storage_items[i] = values[i];
        }
        for (; i < menu->storage_capacity; i++) {
            CLEAR_ITEM_ENTRY(&GAME_STATE->storage_items[i]);
        }
        flag_object_for_removal(menu->lists[1]);
    }
}

/* Initialize the record table pointer, stored value, and group index. */
void init_item_list_group(ItemMenuInputObject *menu) {
    menu->lists[0] = GAME_STATE->item_list;
    menu->groups[0].entry_count = func_800B0718();
    set_group_last_page_index(&menu->groups[0]);
}

/* Opens the storage transfer screen with its destination, item and source menus; returns its task, or 0 if a part
 * fails. */
void * open_twin_souko(s32 option) {
    ObjectNodeHeader *resource_08;
    ItemMenuObjectNode *resource_00;
    ObjectNodeHeader *resource_04;
    ItemMenuInputObject *state;
    void *task;

    task = allocate_flagged_object_node(0);
    state = task + 0x20;
    if (task == 0 ||
        (init_item_list_group(state),
         allocate_item_pointer_list(state) != 0 &&
         (set_item_move_source_and_destination(state, 0),
          resource_08 = create_storage_item_menu(task),
          state->menus[ITEM_MOVE_MENU_COMMANDS] = resource_08,
          resource_08 != 0) &&
         (resource_00 = func_800B3924(task),
          state->menus[ITEM_MOVE_MENU_ITEMS] = resource_00 != 0 ? &resource_00->header : 0,
          resource_00 != 0) &&
         (resource_04 = create_storage_owner_menu(task),
          state->menus[ITEM_MOVE_MENU_STORAGE] = resource_04,
          resource_04 != 0))) {
        if (task != 0) {
            came_bright_set(5);
            obj_disp23_cancel_sw_set(1);
            state->option = option;
            NODE_HEADER(state)->update_callback = &handle_item_move_menu_input;
        }
        return task;
    }
    close_item_move_menu(state);
    return 0;
}

/* Close the menus of the item move screen, mark its task for removal and write the items back to storage. */
void close_item_move_menu(ItemMenuInputObject *menu)
{
    func_800B3A80((s32)menu->menus[ITEM_MOVE_MENU_ITEMS]);
    release_storage_owner_menu(menu->menus[ITEM_MOVE_MENU_STORAGE]);
    release_storage_item_menu(menu->menus[ITEM_MOVE_MENU_COMMANDS]);
    NODE_MARK_REMOVE(menu);
    came_bright_set(3);
    obj_disp23_cancel_sw_set(0);
    write_back_item_table(menu);
}
