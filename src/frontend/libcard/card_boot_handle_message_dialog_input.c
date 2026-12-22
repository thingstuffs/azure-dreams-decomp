#include "frontend/libcard/message_callbacks_api.h"
#include "shared/audio_commands.h"
#include "common.h"
#include "shared/game_work.h"
#include "engine/menu.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "slus.h"
#include "frontend/libcard/message_dialog.h"
#include "shared/pad_state.h"


/* Handles menu exit buttons and repeated left/right selection changes. */
void card_boot_handle_message_dialog_input(CardMessageDialogBody *menu)
{
    s32 direction;
    s32 held_buttons;
    s32 pressed_buttons;
    s32 repeat_delay;
    s32 right_pressed;
    s32 next_delay;
    GameWork *input;

    input = &g_game_work;
    direction = 0;
    held_buttons = input->buttons;
    if (held_buttons == 0) {
        return;
    }
    pressed_buttons = input->pressed_buttons;
    if (pressed_buttons & PAD_CIRCLE) {
        s32 *exit_status;

        SD_Call(AUDIO_CANCEL);
        card_boot_close_message_dialog(1);
        exit_status = menu->result;
        if (exit_status != 0) {
            *exit_status = 1;
        }
    } else if (pressed_buttons & PAD_CROSS) {
        s32 *exit_status;
        s32 *updated_status;
        s32 exit_result;

        SD_Call(AUDIO_ACCEPT);
        exit_status = menu->result;
        if (exit_status != 0) {
            exit_result = card_boot_close_message_dialog(1);
            updated_status = menu->result;
            *updated_status = exit_result;
        } else {
            card_boot_close_message_dialog(1);
        }
    } else if ((held_buttons & (PAD_RIGHT | PAD_LEFT)) != 0 && (pressed_buttons & (PAD_RIGHT | PAD_LEFT)) != 0) {
        menu->repeat_delay = 0;
        pressed_buttons = input->pressed_buttons;
        if (pressed_buttons & PAD_LEFT) {
            direction = -1;
        } else {
            if (pressed_buttons & PAD_RIGHT) {
                direction = 1;
            }
        }
    } else if (held_buttons & (PAD_RIGHT | PAD_LEFT)) {
        repeat_delay = menu->repeat_delay;
        if (repeat_delay >= 3) {
            if (held_buttons & PAD_LEFT) {
                direction = -1;
            } else if (held_buttons & PAD_RIGHT) {
                direction = 1;
            }
        } else {
            next_delay = repeat_delay + 1;
            menu->repeat_delay = next_delay;
        }
    }

    if (direction != 0) {
        s32 new_selection;

        new_selection = advance_index_with_directional_clamp(
            menu->selected_choice,
            direction,
            card_menu_entry_values[menu->entry_index].choice_count);
        if (new_selection != menu->selected_choice) {
            menu->selected_choice = new_selection;
            SD_Call(AUDIO_CURSOR_MOVE);
        }
        card_boot_update_message_choice_highlight(menu);
    }
}
