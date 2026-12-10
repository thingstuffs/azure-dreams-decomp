#include "shared/audio_commands.h"
#include "common.h"
#include "shared/game_work.h"
#include "engine/message.h"
#include "engine/window/choice_info.h"
#include "engine/window/cursor_init.h"

#include "slus.h"


extern void confirm_list_menu_choice(WindowOverlayBody *, void *, void *);

/* Move the two-column menu cursor and handle confirmation input. */
void handle_two_column_menu_input(WindowOverlayBody *menu, void *unused_1, void *unused_2) {
    s32 next_cursor;
    s32 prev_cursor;
    s32 cursor;
    s32 item_count;
    u32 buttons;
    GameWork *input_state;

    input_state = &g_game_work;
    cursor = menu->cursor_index;
    buttons = ((u32)input_state->pressed_buttons);
    if ((buttons & 0x2000) ? 1 : (buttons & 0x8000) != 0) {
        next_cursor = cursor + 1;
        if (cursor & 1) {
            cursor -= 1;
        } else if (next_cursor < menu->message->choice_count) {
            cursor = next_cursor;
        }
        buttons = ((u32)input_state->pressed_buttons);
    }

    if (buttons & 0x4000) {
        next_cursor = cursor + 2;
        if (next_cursor < menu->message->choice_count) {
            cursor = next_cursor;
        } else {
            cursor %= 2;
        }
    } else {
        if (buttons & 0x1000) {
            prev_cursor = cursor - 2;
            if (prev_cursor >= 0) {
                cursor = prev_cursor;
            } else {
                item_count = menu->message->choice_count;
                if (!(item_count & 1)) {
                    cursor = (cursor % 2) + item_count - 2;
                } else if (cursor & 1) {
                    cursor = item_count - 2;
                } else {
                    cursor = item_count - 1;
                }
            }
        }
    }

    if (menu->cursor_index != cursor) {
        SD_Call(AUDIO_CURSOR_MOVE);
        menu->cursor_index = cursor;
    }
    if (((u32)input_state->pressed_buttons) & 0x40) {
        confirm_list_menu_choice(menu, unused_1, unused_2);
    }
}
