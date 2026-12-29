#include "shared/audio_commands.h"
#include "common.h"
#include "shared/game_work.h"
#include "engine/message.h"
#include "engine/window/choice_info.h"
#include "engine/window.h"
#include "slus.h"
#include "shared/pad_state.h"

/* Move the two-column menu cursor and handle confirmation input. */
void handle_two_column_menu_input(WindowOverlayBody *menu, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 next_cursor;
    s32 prev_cursor;
    s32 cursor;
    s32 item_count;
    u32 buttons;
    s32 change_column;
    GameWork *input_state;

    input_state = &g_game_work;
    cursor = menu->head.child_state[WINDOW_CHOICE_CURSOR];
    buttons = input_state->controller.pressed;
    change_column = buttons & PAD_RIGHT;
    if (!change_column) {
        change_column = buttons & PAD_LEFT;
    }
    if (change_column) {
        next_cursor = cursor + 1;
        if (cursor & 1) {
            cursor -= 1;
        } else if (next_cursor < menu->message->choice_count) {
            cursor = next_cursor;
        }
        buttons = input_state->controller.pressed;
    }

    if (buttons & PAD_DOWN) {
        next_cursor = cursor + 2;
        if (next_cursor < menu->message->choice_count) {
            cursor = next_cursor;
        } else {
            cursor %= 2;
        }
    } else {
        if (buttons & PAD_UP) {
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

    if (menu->head.child_state[WINDOW_CHOICE_CURSOR] != cursor) {
        SD_Call(AUDIO_CURSOR_MOVE);
        menu->head.child_state[WINDOW_CHOICE_CURSOR] = cursor;
    }
    if (input_state->controller.pressed & PAD_CROSS) {
        confirm_list_menu_choice(menu, position, sprite);
    }
}
