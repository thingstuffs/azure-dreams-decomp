#include "shared/audio_commands.h"
#include "common.h"
#include "engine/message/controller.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "shared/game_work.h"

#include "slus.h"
#include "shared/pad_state.h"

/* Wrap the cursor on directional input and dispatch the selected action. */
void handle_wrapping_menu_cursor_input(WindowOverlayBody *window, ObjectPosition *position, SpriteFrameState *sprite)
{
    GameWork *runtime;
    u32 flags;
    u16 cursor;
    u32 selection;
    MessageWindow *message;
    MessageWindow *wrap_message;

    runtime = &g_game_work;
    flags = ((u32)runtime->pressed_buttons);
    if (flags & PAD_DOWN) {
        SD_Call(AUDIO_CURSOR_MOVE);
        cursor = window->cursor_state[WINDOW_CHOICE_CURSOR] + 1;
        message = window->message;
        window->cursor_state[WINDOW_CHOICE_CURSOR] = cursor;
        cursor = window->cursor_state[WINDOW_CHOICE_CURSOR];
        selection = cursor % (u32)message->choice_count;
        window->cursor_state[WINDOW_CHOICE_CURSOR] = selection;
    } else if (flags & PAD_UP) {
        SD_Call(AUDIO_CURSOR_MOVE);
        message = window->message;
        cursor = window->cursor_state[WINDOW_CHOICE_CURSOR] + message->choice_count;
        cursor -= 1;
        window->cursor_state[WINDOW_CHOICE_CURSOR] = cursor;
        wrap_message = window->message;
        cursor = window->cursor_state[WINDOW_CHOICE_CURSOR];
        selection = cursor % (u32)wrap_message->choice_count;
        window->cursor_state[WINDOW_CHOICE_CURSOR] = selection;
    }
    if (((u32)runtime->pressed_buttons) & PAD_CROSS) {
        confirm_menu_choice(window, position, sprite);
    }
}
