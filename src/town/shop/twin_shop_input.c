/* Handle twin shop input and submit the selected item's description in either shop input mode. */
#include "shared/object_node.h"
#include "shared/audio_commands.h"
#include "engine/sprite.h"
#include "town/shop/twin_shop_input.h"
#include "engine/message/data.h"
#include "engine/message.h"
#include "shared/pad_state.h"
#include "shared/game_work.h"

/* Look up the item selected by the grid. */
void refresh_selected_item_description(GridMenuObject *grid) {
    submit_item_description(&grid->entry_base[grid->selected_index]);
}

/* Show the selected item's description with fallback text chosen by the building slot check. */
void refresh_selected_item_description_by_building_slots(GridMenuObject *grid) {
    submit_item_description_by_building_slots(&grid->entry_base[grid->selected_index]);
}

/* Handles twin shop input and updates the selected item and page. */
void handle_twin_shop_input(GridMenuObject *menu) {
    GameWork *work;
    s32 held_buttons;
    s32 selection_step;
    s32 selection;
    s32 page;

    work = &g_game_work;
    held_buttons = work->controller.held;
    selection_step = 0;
    if (held_buttons == 0) {
        return;
    }

    if (work->controller.pressed & PAD_TRIANGLE) {
        SD_Call(AUDIO_ACCEPT);
        set_status_from_flagged_total(menu);
        close_twin_shop(NODE_HEADER(menu));
        return;
    }
    if (work->controller.pressed & PAD_CIRCLE) {
        SD_Call(AUDIO_CANCEL);
        runtime_script_state.script_data.variables[SHOP_RESULT_VARIABLE] = 0;
        close_twin_shop(NODE_HEADER(menu));
        return;
    }
    if (work->controller.pressed & PAD_CROSS) {
        confirm_selected_entry(menu);
        return;
    }
    if (!(held_buttons & PAD_DIRECTIONS)) {
        return;
    }

    if (work->controller.pressed & PAD_DIRECTIONS) {
        menu->repeat_ticks = 0;
        if (work->controller.pressed & PAD_LEFT)
            selection_step = -5;
        else if (work->controller.pressed & PAD_RIGHT)
            selection_step = 5;
        else if (work->controller.pressed & PAD_UP)
            selection_step = -1;
        else if (work->controller.pressed & PAD_DOWN)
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
    if (selection == menu->selected_index) {
        return;
    }

    SD_Call(AUDIO_CURSOR_MOVE);
    menu->selected_index = selection;
    if (page != menu->page) {
        menu->page = page;
        set_shop_page_and_selection(menu->window_node, page, selection);
    }
    set_shop_selected_entry(menu->window_node, selection);
    if (work->controller.held & PAD_CROSS) {
        confirm_selected_entry(menu);
    }
    refresh_selected_item_description(menu);
}
