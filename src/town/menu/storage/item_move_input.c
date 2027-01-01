#include "common.h"
#include "shared/audio_commands.h"
#include "shared/game_work.h"
#include "shared/item_ids.h"
#include "shared/pad_state.h"
#include "engine/menu/category_sort.h"
#include "slus.h"
#include "town.h"
#include "town/menu/storage/item_transfer_menu.h"
#include "town/shop.h"
#include "town/shop/object.h"
#include "town/shop/storage_page.h"

/* Input for moving and sorting items between the carried and the stored list, and the move itself.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc, and those that others
 * call are called only from near by. */

/* Move the selected item and return 0. A full destination gives 2 when the carried list is active and 1 otherwise.
 * An empty source gives 4. A familiar gives 3 when the carried list is active. */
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
        if (menu->active_list == ITEM_MOVE_MENU_ITEMS) {
            move_status = 2;
        }
    } else {
        source_index = menu->source_index;
        if (menu->groups[source_index].count == 0) {
            move_status = 4;
        } else {
            selected_item = menu->lists[source_index][menu->groups[source_index].selected_index];
            if (menu->active_list == ITEM_MOVE_MENU_ITEMS && selected_item->kind == ITEM_KIND_FAMILIAR) {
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
                remove_selected_entry_from_list(menu->lists[source_group], menu->groups[source_group].selected_index);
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

/* Sort the currently selected carried or stored item list. */
static void sort_selected_record_entries(ItemMenuInputObject *menu) {
    sort_entries_by_category(menu->lists[menu->source_index]);
}

/* Handles item moves, sorting, page changes, and repeated cursor input, then updates menu transitions. */
void handle_item_move_menu_input(ItemMenuInputObject *menu) {
    GameWork *work = &g_game_work;
    s32 held_buttons = work->controller.held;
    s32 pressed_buttons;
    s32 cursor_step = 0;
    s32 move_result;
    s32 repeat_ticks;
    s32 repeat_buttons;

    if (held_buttons != 0) {
        pressed_buttons = work->controller.pressed;
        if (pressed_buttons & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            start_closing_item_move_menu(NODE_HEADER(menu));
        } else if (pressed_buttons & PAD_CROSS) {
            move_result = move_item_to_list(menu);
            if (move_result == 0) {
                SD_Call(AUDIO_MENU_CONFIRM);
                clamp_selection_and_refresh_menus(menu);
            } else if (move_result == 3) {
                SD_Call(AUDIO_REFUSED);
            }
        } else if (pressed_buttons & PAD_SQUARE) {
            SD_Call(AUDIO_MENU_CONFIRM);
        } else if (pressed_buttons & PAD_TRIANGLE) {
            SD_Call(AUDIO_MENU_CONFIRM);
            sort_selected_record_entries(menu);
            clamp_selection_and_refresh_menus(menu);
        } else if (pressed_buttons & PAD_L1) {
            set_item_move_source_and_destination(menu, ITEM_MOVE_MENU_ITEMS);
        } else if (pressed_buttons & PAD_L2) {
            set_item_move_source_and_destination(menu, ITEM_MOVE_MENU_STORAGE);
        } else if ((held_buttons & PAD_DIRECTIONS) != 0) {
            if (pressed_buttons & PAD_DIRECTIONS) {
                menu->input_repeat_ticks = 0;
                pressed_buttons = work->controller.pressed;
                if (pressed_buttons & PAD_LEFT) {
                    cursor_step = -5;
                } else if (pressed_buttons & PAD_RIGHT) {
                    cursor_step = 5;
                } else if (pressed_buttons & PAD_UP) {
                    cursor_step = -1;
                } else if (pressed_buttons & PAD_DOWN) {
                    cursor_step = 1;
                }
            } else {
                repeat_ticks = menu->input_repeat_ticks;
                if (repeat_ticks >= 5) {
                    if (held_buttons & PAD_LEFT) {
                        cursor_step = -5;
                    } else if (held_buttons & PAD_RIGHT) {
                        cursor_step = 5;
                    } else {
                        repeat_buttons = work->controller.held;
                        if (repeat_buttons & PAD_UP) {
                            cursor_step = -1;
                        } else if (repeat_buttons & PAD_DOWN) {
                            cursor_step = 1;
                        }
                    }
                    menu->input_repeat_ticks--;
                } else {
                    menu->input_repeat_ticks = repeat_ticks + 1;
                }
            }
            if (cursor_step != 0) {
                SD_Call(AUDIO_CURSOR_MOVE);
                update_active_entry_and_notify_handlers(menu, cursor_step);
            }
        }
    }

    ease_paired_objects_to_presets(menu);
}
