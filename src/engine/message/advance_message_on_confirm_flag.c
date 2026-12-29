#include "engine/message/callbacks.h"
#include "slus.h"
#include "engine/message.h"
#include "shared/audio_commands.h"



/* On an advance request, queue a fast CD fade and resume the message window. */
void advance_message_on_confirm_flag(MessageWindow *window) {
    if (window->advance_requested != 0) {
        SD_Call(AUDIO_FADE_CD_FAST);
        window->message_handler = &update_message_window;
    }
}
