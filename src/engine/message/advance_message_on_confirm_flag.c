#include "engine/message/callbacks.h"
#include "slus.h"
#include "engine/message.h"
#include "shared/audio_commands.h"



/* Call SD_Call and update the object's handler when its flag is set. */
void advance_message_on_confirm_flag(MessageWindow *window) {
    if (window->advance_requested != 0) {
        SD_Call(AUDIO_FADE_CD_FAST);
        window->message_handler = &update_message_window;
    }
}
