#include "shared/audio_commands.h"
#include "common.h"

#include "slus.h"
#include "engine/message.h"

/* Fades the CD sound out fast and makes update_message_window the window's handler. */
void fade_cd_and_resume_message(MessageWindow *window) {
    SD_Call(AUDIO_FADE_CD_FAST);
    window->message_handler = &update_message_window;
}
