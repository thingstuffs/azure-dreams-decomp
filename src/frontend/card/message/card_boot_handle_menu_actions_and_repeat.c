#include "shared/pad_state.h"
#include "common.h"
#include "frontend/card.h"
#include "frontend/card/message.h"
#include "frontend/card/server_aliases.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/message_display.h"
#include "shared/audio_commands.h"

/* Handles the message dialog's confirm button and its left and right choice changes with key repeat. */
void card_dev_handle_message_dialog_input(CardDevDialogDisplay *menu) {
    s32 held_buttons;
    s32 pressed_buttons;
    s32 step;
    s32 repeat_ticks;

    held_buttons = boot_pad_state.held;
    step = 0;
    if (held_buttons != 0) {
        pressed_buttons = boot_pad_state.pressed;
        if (!(pressed_buttons & PAD_CROSS)) {
            if (pressed_buttons & PAD_CIRCLE) {
                s32 action_result;
                s32 *result_out;

                card_server_SD_Call(AUDIO_ACCEPT);
                if (menu->result_slot != NULL) {
                    action_result = close_card_message_and_return_selection(1);
                    result_out = menu->result_slot;
                    *result_out = action_result;
                } else {
                    close_card_message_and_return_selection(1);
                }
            } else if (held_buttons & (PAD_RIGHT | PAD_LEFT)) {
                if (pressed_buttons & (PAD_RIGHT | PAD_LEFT)) {
                    menu->repeat_ticks = 0;
                    pressed_buttons = boot_pad_state.pressed;
                    if (pressed_buttons & PAD_LEFT) {
                        step = -1;
                    } else if (pressed_buttons & PAD_RIGHT) {
                        step = 1;
                    }
                } else {
                    repeat_ticks = menu->repeat_ticks;
                    if (repeat_ticks >= 3) {
                        if (held_buttons & PAD_LEFT) {
                            step = -1;
                        } else if (held_buttons & PAD_RIGHT) {
                            step = 1;
                        }
                    } else {
                        menu->repeat_ticks = repeat_ticks + 1;
                    }
                }
            }
        }

        if (step != 0) {
            s32 selection;
            s32 layout_index;

            card_server_SD_Call(AUDIO_CURSOR_MOVE);
            layout_index = menu->layout_index;
            selection = card_server_advance_index_with_directional_clamp(
                menu->selection, step, card_dev_dialog_layouts[layout_index].choice_count);
            menu->selection = selection;
            card_dev_update_message_choice_highlight(menu);
        }
    }
}
