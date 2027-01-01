#include "engine/message.h"
#include "shared/game_work.h"
#include "shared/pad_state.h"

/* Resume at timeout or, if skipping is enabled, immediately while Circle is held. */
void wait_message_countdown(MessageWindow *window) {
    GameWork *game_work = &g_game_work;

    if (window->skip_disabled == 0) {
        if ((game_work->controller.held & PAD_CIRCLE) != 0) {
            if (window->text_advance_mode == MESSAGE_TEXT_PACED) {
                window->text_advance_mode = MESSAGE_TEXT_HELD_SKIP;
            }
            window->countdown = 0;
            window->message_handler = update_message_window;
            return;
        }
    }

    window->countdown -= 1;
    if (window->countdown <= 0) {
        window->message_handler = update_message_window;
    }
}
