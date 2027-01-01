/* Open and close the item transfer menus and copy the stored items back when the menus close. */
#include "shared/object_node.h"
#include "town/menu/storage/item_transfer_menu.h"
#include "shared/object_flags.h"
#include "town/shop.h"
#include "engine/resource.h"
#include "shared/game_state.h"
#include "town/shop/item_lookup.h"
#include "shared/item_ids.h"

/* Collects pointers to the occupied storage slots and ends the list with 0. */
void collect_storage_item_pointers(DungeonItemEntry **entries, s32 entry_count) {
    DungeonItemEntry **output;
    DungeonItemEntry *storage;
    s32 entry_index;

    output = entries;
    entry_index = 0;
    if (entry_count > 0) {
        storage = GAME_STATE->storage_items;
        do {
            if (storage[entry_index].kind != ITEM_KIND_NONE) {
                *output = &storage[entry_index];
                output += 1;
            }
            entry_index += 1;
        } while (entry_index < entry_count);
    }
    *output = NULL;
}

/* Count the item pointers before the list terminator. */
s32 count_nonzero_entries(DungeonItemEntry **entries) {
    s32 count = 0;

    while (entries[count] != NULL) {
        count++;
    }
    return count;
}

/* Allocates the storage item list, fills it up to the selected capacity and counts its entries; returns the list, or
 * null. */
DungeonItemEntry **create_item_pointer_list(ItemMenuInputObject *menu) {
    DungeonItemEntry **storage_list;
    s32 storage_capacity;

    storage_list = alloc_node_body(0x100);
    menu->lists[ITEM_MOVE_MENU_STORAGE] = storage_list;
    if (storage_list != NULL) {
        storage_capacity = get_storage_capacity_by_home_rank();
        menu->storage_capacity = storage_capacity;
        collect_storage_item_pointers(menu->lists[ITEM_MOVE_MENU_STORAGE], storage_capacity);
        menu->groups[ITEM_MOVE_MENU_STORAGE].count = count_nonzero_entries(menu->lists[ITEM_MOVE_MENU_STORAGE]);
        set_group_last_page_index(&menu->groups[ITEM_MOVE_MENU_STORAGE]);
    }
    return menu->lists[ITEM_MOVE_MENU_STORAGE];
}

/* Copies the listed items back into the storage, up to the first empty entry, and clears the rest of the slots that
 * the player's home offers. */
void write_back_item_table(ItemMenuInputObject *menu) {
    DungeonItemEntry saved_items[64];
    DungeonItemEntry *item;
    s32 i;

    if (menu->lists[ITEM_MOVE_MENU_STORAGE] != NULL) {
        for (i = 0; i < menu->storage_capacity; i++) {
            item = menu->lists[ITEM_MOVE_MENU_STORAGE][i];
            if (item == NULL) {
                break;
            }
            saved_items[i] = *item;
        }
        for (i = 0; i < menu->storage_capacity; i++) {
            if (menu->lists[ITEM_MOVE_MENU_STORAGE][i] == NULL) {
                break;
            }
            GAME_STATE->storage_items[i] = saved_items[i];
        }
        for (; i < menu->storage_capacity; i++) {
            CLEAR_ITEM_ENTRY(&GAME_STATE->storage_items[i]);
        }
        flag_object_for_removal(menu->lists[ITEM_MOVE_MENU_STORAGE]);
    }
}

/* Points list 0 at the carried item list and sets its entry count and last page. */
void init_item_list_group(ItemMenuInputObject *menu) {
    menu->lists[ITEM_MOVE_MENU_ITEMS] = GAME_STATE->item_list;
    menu->groups[ITEM_MOVE_MENU_ITEMS].count = count_town_items_at_fixed_table_b();
    set_group_last_page_index(&menu->groups[ITEM_MOVE_MENU_ITEMS]);
}

static __inline__ DungeonItemEntry **init_item_move_lists(ItemMenuInputObject *menu) {
    init_item_list_group(menu);
    return create_item_pointer_list(menu);
}

static __inline__ ObjectNodeHeader *open_item_move_commands(ItemMenuInputObject *menu, ObjectNodeHeader *task) {
    ObjectNodeHeader *commands;

    set_item_move_source_and_destination(menu, ITEM_MOVE_MENU_ITEMS);
    commands = create_storage_command_menu(task);
    menu->menus[ITEM_MOVE_MENU_COMMANDS] = commands;
    return commands;
}

static __inline__ ItemMenuObjectNode *open_carried_item_list(ItemMenuInputObject *menu, ObjectNodeHeader *task) {
    ItemMenuObjectNode *items;

    items = create_carried_item_menu(task);
    menu->menus[ITEM_MOVE_MENU_ITEMS] = items != NULL ? &items->header : NULL;
    return items;
}

static __inline__ ObjectNodeHeader *open_storage_item_list(ItemMenuInputObject *menu, ObjectNodeHeader *task) {
    ObjectNodeHeader *storage;

    storage = create_storage_owner_menu(task);
    menu->menus[ITEM_MOVE_MENU_STORAGE] = storage;
    return storage;
}

/* Open the storage transfer screen with command, carried-item and storage menus. Return the task or null if setup
 * fails. */
ObjectNodeHeader *open_twin_souko(s32 option) {
    ItemMenuInputObject *menu;
    ObjectNodeHeader *task;

    task = alloc_flagged_object_node(0);
    menu = NODE_BODY(task);
    if (task == NULL ||
        (init_item_move_lists(menu) != NULL &&
         open_item_move_commands(menu, task) != NULL &&
         open_carried_item_list(menu, task) != NULL &&
         open_storage_item_list(menu, task) != NULL)) {
        if (task != NULL) {
            came_bright_set(5);
            obj_disp23_cancel_sw_set(1);
            menu->option = option;
            NODE_HEADER(menu)->update_callback = &handle_item_move_menu_input;
        }
        return task;
    }
    close_item_move_menu(menu);
    return NULL;
}

/* Close the menus of the item move screen, mark its task for removal and write the items back to storage. */
void close_item_move_menu(ItemMenuInputObject *menu) {
    release_carried_item_menu(menu->menus[ITEM_MOVE_MENU_ITEMS]);
    release_storage_owner_menu(menu->menus[ITEM_MOVE_MENU_STORAGE]);
    release_storage_command_menu(menu->menus[ITEM_MOVE_MENU_COMMANDS]);
    NODE_MARK_REMOVE(menu);
    came_bright_set(3);
    obj_disp23_cancel_sw_set(0);
    write_back_item_table(menu);
}
