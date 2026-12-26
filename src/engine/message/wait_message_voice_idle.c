#include "common.h"


#include "engine/message.h"
#include "slus.h"

/* Advance the object's callback once the channel 4 blocking status clears. */
void wait_message_voice_idle(MessageWindow *window) {
    if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_STARTING) {
        play_message_advance_sound(window);
    }
}
