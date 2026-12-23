#include "engine/message/callbacks.h"
#include "slus.h"
#include "engine/message.h"
#include "shared/audio_commands.h"



/* When the object's flag is set, call SD_Call and set its handler to update_message_window. */
void advance_message_on_ready_flag(MessageWindow *window) {
    if (window->advance_requested != 0) {
        SD_Call(AUDIO_FADE_CD_FAST);
        window->message_handler = &update_message_window;
    }
}
