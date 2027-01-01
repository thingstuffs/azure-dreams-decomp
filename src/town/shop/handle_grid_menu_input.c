#include "shared/object_node.h"
#include "shared/audio_commands.h"
#include "engine/script.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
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
    s32 selection_step;
    s32 selection;
    s32 page;
    pad_state = &g_game_work;
    held_buttons = pad_state->controller.held;
    selection_step = 0;
    if (held_buttons == 0)
        return;
    if (menu->entry_count == 0) {
        if (pad_state->controller.pressed & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            runtime_script_state.script_data.variables[SHOP_RESULT_VARIABLE] = 0;
            close_twin_shop(NODE_HEADER(menu));
        }
        return;
    }
    if (pad_state->controller.pressed & PAD_CIRCLE) {
        SD_Call(AUDIO_CANCEL);
        runtime_script_state.script_data.variables[SHOP_RESULT_VARIABLE] = 0;
        close_twin_shop(NODE_HEADER(menu));
        return;
    }
    if (pad_state->controller.pressed & PAD_CROSS) {
        SD_Call(AUDIO_ACCEPT);
        runtime_script_state.script_data.variables[SHOP_RESULT_VARIABLE] = 1;
        close_twin_shop(NODE_HEADER(menu));
        menu->entry_base[menu->selected_index].flags |= SHOP_ENTRY_SELECTED;
        return;
    }
    if (!(held_buttons & PAD_DIRECTIONS))
        return;
    if (pad_state->controller.pressed & PAD_DIRECTIONS) {
        menu->repeat_ticks = 0;
        if (pad_state->controller.pressed & PAD_LEFT)
            selection_step = -5;
        else if (pad_state->controller.pressed & PAD_RIGHT)
            selection_step = 5;
        else if (pad_state->controller.pressed & PAD_UP)
            selection_step = -1;
        else if (pad_state->controller.pressed & PAD_DOWN)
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
            menu->repeat_ticks--;
        } else {
            menu->repeat_ticks++;
            return;
        }
    }
    selection = advance_index_with_directional_clamp(menu->selected_index, selection_step, menu->entry_count);
    page = selection / 5;
    if (selection == menu->selected_index)
        return;
    SD_Call(AUDIO_CURSOR_MOVE);
    menu->selected_index = selection;
    if (page != menu->page) {
        menu->page = page;
        set_shop_page_and_selection(menu->window_node, page, selection);
    }
    set_shop_selected_entry(menu->window_node, selection);
    refresh_selected_item_description_by_building_slots(menu);
}
