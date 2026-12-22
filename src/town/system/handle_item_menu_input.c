#include "shared/audio_commands.h"
#include "common.h"
#include "shared/game_work.h"
#include "town/shop/item.h"
#include "town.h"
#include "town/shop/item_menu_actions.h"
#include "shared/pad_state.h"


extern void SD_Call();

/* Handles menu actions and directional input with held-button repeat. */
void handle_item_menu_input(ItemMenuInput *menu)
{
    s32 direction;
    s32 move_mode;
    s32 repeat_ticks;
    s32 held_buttons;
    s32 repeat_buttons;
    s32 pressed_buttons;
    GameWork *pad_state;

    direction = 0;
    move_mode = direction;
    pad_state = &g_game_work;
    held_buttons = pad_state->buttons;
    if (held_buttons == 0) {
        return;
    }

    pressed_buttons = pad_state->pressed_buttons;
    if (pressed_buttons & PAD_CIRCLE) {
        SD_Call(AUDIO_CANCEL, pad_state);
        set_item_menu_secondary_handler(menu->owner);
        return;
    }

    if (pressed_buttons & PAD_CROSS) {
        SD_Call(AUDIO_MENU_CONFIRM, pad_state);
        dispatch_item_menu_request_result(menu);
        return;
    }

    if (!(held_buttons & (PAD_UP | PAD_DOWN))) {
        return;
    }

    if (pressed_buttons & PAD_DOWN) {
        menu->repeat_ticks = 0;
        move_mode = 4;
        direction = 1;
    } else if (pressed_buttons & PAD_UP) {
        menu->repeat_ticks = 0;
        move_mode = 4;
        direction = -1;
    } else {
        repeat_ticks = menu->repeat_ticks;
        if (repeat_ticks >= 5) {
            menu->repeat_ticks = repeat_ticks - 3;
            repeat_buttons = pad_state->buttons;
            if (repeat_buttons & PAD_DOWN) {
                direction = 1;
                move_mode = 4;
            } else if (repeat_buttons & PAD_UP) {
                direction = -1;
                move_mode = 4;
            }
        } else {
            menu->repeat_ticks = repeat_ticks + 1;
        }
    }

    if (direction == 0) {
        return;
    }
    SD_Call(AUDIO_CURSOR_MOVE, pad_state);
    change_item_menu_selection(menu->object, direction, move_mode);

    return;
}
