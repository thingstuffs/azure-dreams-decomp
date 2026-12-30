/* Update item menu record g01150. */
#include "shared/audio_commands.h"
#include "town/shop/item_menu/inventory_input_and_page_updates.h"
#include "town/shop/item.h"
#include "engine/graphics.h"
#include "shared/pad_state.h"
#include "shared/game_state.h"
#include "engine/effect.h"

/* Refill the item menu's icons, page indicators, current page and page parts, after a sort or a page change. */
void refresh_item_menu_page(ItemMenuObject *menu) {
    populate_item_menu_icons(menu);
    update_item_menu_page_indicators(menu);
    populate_current_item_menu_page(menu);
    populate_item_menu_page_entries(menu->parts, menu);
    noop_item_menu_page(menu->parts, menu);
}

/* Disables the menu and opens the selected entry's display controller in a two-column, five-row layout. */
ObjectNodeHeader *open_selected_item_display(ItemMenuObject *menu) {
    s32 x_pos;
    s32 page_slot;

    page_slot = menu->menu->position % ITEM_MENU_PAGE_SIZE;
    x_pos = -180;
    if ((page_slot / 5) != 0) {
        x_pos = 40;
    }
    menu->enabled = 0;
    return create_item_menu_display_controller(menu->owner, menu->menu->position, x_pos,
                                               ((page_slot % 5) * 24) - 128,
                                               menu->menu->entries[menu->menu->position]);
}

/* Store the selected-entry display controller and restore the saved update callback once it exists. */
void retry_open_item_display(ItemMenuObject *menu) {
    menu->menu->display_controller = open_selected_item_display(menu);
    if (menu->menu->display_controller != NULL) {
        ITEM_MENU_OBJECT_NODE(menu)->header.update_callback = menu->saved_update;
    }
}

/* Circle closes the menu, Cross opens the selection and Triangle sorts. Move by one row or five entries and refresh
 * on a page change. */
void update_item_menu_selection(ItemMenuObject *obj) {
    s32 held_buttons;
    s32 move_step;
    s32 next_position;
    s32 next_page;
    ItemMenuState *action_inner;
    ItemMenuState *move_inner;
    ItemMenuState *selection;
    ItemMenuState *refreshed_inner;

    held_buttons = g_game_work.controller.held;
    move_step = 0;
    if (held_buttons == 0) {
        return;
    }
    if (obj->enabled == 0) {
        return;
    }
    if (obj->menu->count == 0) {
        if (g_game_work.controller.pressed & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            set_item_menu_release_callback(obj->owner);
        }
        return;
    }

    if (g_game_work.controller.pressed & PAD_CIRCLE) {
        SD_Call(AUDIO_CANCEL);
        set_item_menu_release_callback(obj->owner);
        return;
    }
    if (g_game_work.controller.pressed & PAD_CROSS) {
        SD_Call(AUDIO_ACCEPT);
        obj->menu->display_controller = open_selected_item_display(obj);
        if (obj->menu->display_controller != NULL) {
            return;
        }
        obj->saved_update = ITEM_MENU_OBJECT_NODE(obj)->header.update_callback;
        ITEM_MENU_OBJECT_NODE(obj)->header.update_callback = retry_open_item_display;
        return;
    } else if (g_game_work.controller.pressed & PAD_TRIANGLE) {
        SD_Call(AUDIO_MENU_CONFIRM);
        sort_entries_by_category(GAME_STATE->item_list);
        refresh_item_menu_page(obj);
        action_inner = obj->menu;
        submit_item_description(action_inner->entries[action_inner->position]);
        return;
    }

    if (!(held_buttons & PAD_DIRECTIONS)) {
        return;
    }
    if (g_game_work.controller.pressed & PAD_DIRECTIONS) {
        obj->repeat_delay = 0;
        if (g_game_work.controller.pressed & PAD_LEFT)
            move_step = -5;
        else if (g_game_work.controller.pressed & PAD_RIGHT)
            move_step = 5;
        else if (g_game_work.controller.pressed & PAD_UP)
            move_step = -1;
        else if (g_game_work.controller.pressed & PAD_DOWN)
            move_step = 1;
    } else {
        if (obj->repeat_delay >= 5) {
            if (held_buttons & PAD_LEFT)
                move_step = -5;
            else if (held_buttons & PAD_RIGHT)
                move_step = 5;
            else if (held_buttons & PAD_UP)
                move_step = -1;
            else if (held_buttons & PAD_DOWN)
                move_step = 1;
            obj->repeat_delay--;
        } else {
            obj->repeat_delay++;
            return;
        }
    }

    move_inner = obj->menu;
    next_position = advance_index_with_directional_clamp(move_inner->position, move_step, move_inner->count);
    selection = obj->menu;
    if (next_position >= selection->count) {
        selection->position = next_position;
        return;
    }
    if (next_position == selection->position) {
        return;
    }
    SD_Call(AUDIO_CURSOR_MOVE);
    obj->menu->position = next_position;
    next_page = obj->menu->position / ITEM_MENU_PAGE_SIZE;
    position_item_menu_cursors(obj);
    refreshed_inner = obj->menu;
    submit_item_description(refreshed_inner->entries[refreshed_inner->position]);
    if (next_page == obj->menu->page) {
        return;
    }
    if (next_page < obj->menu->page) {
        obj->parts[ITEM_PART_PREVIOUS_PAGE]->position->color.word = item_menu_page_indicator_flash_color;
    } else {
        obj->parts[ITEM_PART_NEXT_PAGE]->position->color.word = item_menu_page_indicator_flash_color;
    }
    obj->menu->page = next_page;
    refresh_item_menu_page(obj);
}

/* Advance the cursor stream, ease both side indicators toward grey, then handle input. */
void update_item_menu_frame(ItemMenuObject *entity) {
    advance_timed_tagged_stream(&entity->cursor);
    fade_color_to_gray(entity->parts[ITEM_PART_PREVIOUS_PAGE], 0);
    fade_color_to_gray(entity->parts[ITEM_PART_NEXT_PAGE], 0);
    update_item_menu_selection(entity);
}

/* Ramp the display block open over five steps, then install the steady-state update callback. */
void update_item_menu_open_ramp(ItemMenuObject *object) {
    object->links.display->scale_y = (object->open_step << 12) / 5;
    object->open_step++;
    if (object->open_step < 6) {
    } else {
        ITEM_MENU_OBJECT_NODE(object)->header.update_callback = update_item_menu_frame;
    }
    update_item_menu_selection(object);
}
