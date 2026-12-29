/* Item menu request input and its file-private helper. */
#include "shared/audio_commands.h"
#include "common.h"
#include "town/shop/item_menu_actions.h"
#include "town/shop/item_menu_cursor_transition_g00601.h"
#include "shared/game_work.h"
#include "town/shop/item.h"
#include "slus.h"
#include "shared/pad_state.h"
#include "town/system_callbacks_api.h"



/* Runs the menu's callback for the request; a result of 1 or 2 sets the update that releases the menu's child or the
 * menu itself. */
static void dispatch_item_menu_request_result(ItemMenuInput *request) {
    s32 result_code;

    result_code = invoke_item_menu_object_callback(request->list_node, request->callback_arg);
    if (result_code == 1) {
        set_item_menu_secondary_handler(request->owner);
        return;
    }
    if (result_code == 2) {
        set_item_menu_release_callback(request->owner);
        return;
    }
}

/* Item menu input: Circle cancels, Cross confirms, Up and Down move the selection and repeat while held. */
void handle_item_menu_input(ItemMenuInput *menu)
{
    s32 direction;
    s32 transition_duration;
    s32 repeat_ticks;
    s32 held_buttons;
    s32 repeat_buttons;
    s32 pressed_buttons;

    direction = 0;
    transition_duration = direction;
    held_buttons = g_game_work.controller.held;
    if (held_buttons == 0) {
        return;
    }

    pressed_buttons = g_game_work.controller.pressed;
    if (pressed_buttons & PAD_CIRCLE) {
        SD_Call(AUDIO_CANCEL);
        set_item_menu_secondary_handler(menu->owner);
        return;
    }

    if (pressed_buttons & PAD_CROSS) {
        SD_Call(AUDIO_MENU_CONFIRM);
        dispatch_item_menu_request_result(menu);
        return;
    }

    if (!(held_buttons & (PAD_UP | PAD_DOWN))) {
        return;
    }

    if (pressed_buttons & PAD_DOWN) {
        menu->repeat_ticks = 0;
        transition_duration = 4;
        direction = 1;
    } else if (pressed_buttons & PAD_UP) {
        menu->repeat_ticks = 0;
        transition_duration = 4;
        direction = -1;
    } else {
        repeat_ticks = menu->repeat_ticks;
        if (repeat_ticks >= 5) {
            menu->repeat_ticks = repeat_ticks - 3;
            repeat_buttons = g_game_work.controller.held;
            if (repeat_buttons & PAD_DOWN) {
                direction = 1;
                transition_duration = 4;
            } else if (repeat_buttons & PAD_UP) {
                direction = -1;
                transition_duration = 4;
            }
        } else {
            menu->repeat_ticks = repeat_ticks + 1;
        }
    }

    if (direction == 0) {
        return;
    }
    SD_Call(AUDIO_CURSOR_MOVE);
    change_item_menu_selection(menu->list_node, direction, transition_duration);

    return;
}
