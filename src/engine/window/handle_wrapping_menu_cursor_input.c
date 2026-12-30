#include "shared/audio_commands.h"
#include "common.h"
#include "engine/message/controller.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "shared/game_work.h"

#include "slus.h"
#include "shared/pad_state.h"

/* Moves the choice cursor with Up and Down, wrapping around, and confirms the choice on Cross. */
void handle_wrapping_menu_cursor_input(WindowOverlayBody *window, ObjectPosition *position, SpriteFrameState *sprite) {
    GameWork *runtime;
    u32 pressed_buttons;
    u16 cursor;
    u32 selection;
    MessageWindow *message;
    MessageWindow *wrap_message;

    runtime = &g_game_work;
    pressed_buttons = runtime->controller.pressed;
    if (pressed_buttons & PAD_DOWN) {
        SD_Call(AUDIO_CURSOR_MOVE);
        message = window->message;
        window->head.child_state[WINDOW_CHOICE_CURSOR]++;
        cursor = window->head.child_state[WINDOW_CHOICE_CURSOR];
        selection = cursor % (u32)message->choice_count;
        window->head.child_state[WINDOW_CHOICE_CURSOR] = selection;
    } else if (pressed_buttons & PAD_UP) {
        SD_Call(AUDIO_CURSOR_MOVE);
        message = window->message;
        cursor = window->head.child_state[WINDOW_CHOICE_CURSOR] + message->choice_count;
        cursor -= 1;
        window->head.child_state[WINDOW_CHOICE_CURSOR] = cursor;
        wrap_message = window->message;
        cursor = window->head.child_state[WINDOW_CHOICE_CURSOR];
        selection = cursor % (u32)wrap_message->choice_count;
        window->head.child_state[WINDOW_CHOICE_CURSOR] = selection;
    }
    if (runtime->controller.pressed & PAD_CROSS) {
        confirm_menu_choice(window, position, sprite);
    }
}
