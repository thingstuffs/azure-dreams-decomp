#include "shared/object_node.h"
#include "shared/audio_commands.h"
#include "engine/script.h"
#include "common.h"
#include "shared/game_work.h"
#include "engine/menu.h"
#include "slus.h"
#include "town/shop.h"
#include "engine/message/data.h"
#include "engine/message.h"
#include "shared/pad_state.h"

/* Handles grid menu navigation, confirmation, and cancellation. */
void handle_grid_menu_input(GridMenuObject *menu) {
    GameWork *pad_state;
    s32 held_buttons;
    s32 pressed_buttons;
    s32 selection_step;
    s32 repeat_ticks;
    s32 selection;
    s32 row;
    DungeonItemEntry *selected_entry;
    pad_state = &g_game_work;
    held_buttons = pad_state->buttons;
    selection_step = 0;
    if (held_buttons == 0)
        return;
    if (menu->entry_count == 0) {
        if ((pad_state->pressed_buttons) & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            runtime_script_state.variables[14] = 0;
            close_twin_shop(NODE_HEADER(menu));
        }
        return;
    }
    pressed_buttons = (pad_state->pressed_buttons);
    if (pressed_buttons & PAD_CIRCLE) {
        SD_Call(AUDIO_CANCEL);
        runtime_script_state.variables[14] = 0;
        close_twin_shop(NODE_HEADER(menu));
        return;
    }
    if (pressed_buttons & PAD_CROSS) {
        SD_Call(AUDIO_ACCEPT);
        runtime_script_state.variables[14] = 1;
        close_twin_shop(NODE_HEADER(menu));
        selected_entry = (DungeonItemEntry *)(menu->selected_index * sizeof(*selected_entry) + (unsigned long)menu->entry_base);
        selected_entry->flags |= 0x20;
        return;
    }
    if (!(held_buttons & PAD_DIRECTIONS))
        return;
    if ((pad_state->pressed_buttons) & PAD_DIRECTIONS) {
        menu->repeat_ticks = 0;
        pressed_buttons = pad_state->pressed_buttons;
        if (pressed_buttons & PAD_LEFT)
            selection_step = -5;
        else if (pressed_buttons & PAD_RIGHT)
            selection_step = 5;
        else if (pressed_buttons & PAD_UP)
            selection_step = -1;
        else if (pressed_buttons & PAD_DOWN)
            selection_step = 1;
    } else {
        if (menu->repeat_ticks >= 9) {
            if (held_buttons & PAD_LEFT)
                selection_step = -5;
            else if (held_buttons & PAD_RIGHT)
                selection_step = 5;
            else if (held_buttons & PAD_UP)
                selection_step = -1;
            else if (held_buttons & PAD_DOWN)
                selection_step = 1;
            repeat_ticks = menu->repeat_ticks;
            menu->repeat_ticks = repeat_ticks - 1;
        } else {
            menu->repeat_ticks++;
            return;
        }
    }
    selection = advance_index_with_directional_clamp(menu->selected_index, selection_step, menu->entry_count);
    row = selection / 5;
    if (selection == menu->selected_index)
        return;
    SD_Call(AUDIO_CURSOR_MOVE);
    menu->selected_index = selection;
    if (row != menu->selected_row) {
        menu->selected_row = row;
        set_shop_page_and_selection(menu->subrecord, row, selection);
    }
    set_shop_selected_entry(menu->subrecord, selection);
    refresh_selected_item_name_with_fallback(menu);
}
