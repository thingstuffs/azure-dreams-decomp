/* Input for moving and sorting items between the carried and the stored list. */
#include "shared/audio_commands.h"
#include "common.h"
#include "slus/sort_rank_81540.h"

#include "shared/game_work.h"
#include "town/shop.h"
#include "town/shop/resource_entry_initialization_g01156.h"
#include "town/shop/object.h"
#include "slus.h"
#include "shared/pad_state.h"


/* Sort the currently selected carried or stored item list. */
static void sort_selected_record_entries(ItemMenuInputObject *menu) {
    sort_entries_by_category(menu->lists[menu->source_index]);
}

/* Handles item moves, sorting, page changes, and repeated cursor input, then updates menu transitions. */
void handle_item_move_menu_input(ItemMenuInputObject *menu) {
    GameWork *pad_state = &g_game_work;
    s32 held_buttons = pad_state->controller.held;
    s32 pressed_buttons;
    s32 cursor_step = 0;
    s32 select_result;
    s32 repeat_ticks;
    s32 held_directions;

    if (held_buttons != 0) {
        pressed_buttons = pad_state->controller.pressed;
        if (pressed_buttons & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            start_closing_item_move_menu(NODE_HEADER(menu));
        } else if (pressed_buttons & PAD_CROSS) {
            select_result = move_item_to_list(menu);
            if (select_result == 0) {
                SD_Call(AUDIO_MENU_CONFIRM);
                clamp_selection_and_refresh_menus(menu);
            } else if (select_result == 3) {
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
                pressed_buttons = pad_state->controller.pressed;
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
                        held_directions = pad_state->controller.held;
                        if (held_directions & PAD_UP) {
                            cursor_step = -1;
                        } else if (held_directions & PAD_DOWN) {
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
