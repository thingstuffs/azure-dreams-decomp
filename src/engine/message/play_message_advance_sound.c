#include "shared/audio_commands.h"
#include "common.h"
#include "m2c_compat.h"

#include "slus.h"
#include "engine/message.h"

/* Calls SD_Call with 0xB4 and installs update_message_window as the next handler. */
void play_message_advance_sound(MessageWindow *window) {
    SD_Call(AUDIO_MESSAGE_ADVANCE);
    window->message_handler = &update_message_window;
}
