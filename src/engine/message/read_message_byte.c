#include "engine/message.h"
#include "slus/data.h"

/* Select the camera target slot and load its default byte. */
void read_message_camera_target_and_cue_param(MessageWindow *window) {
    window->controller->speaker_id = *window->cursor++;
    window->controller->cd_cue_param = cd_cue_defaults_by_target_slot[window->controller->speaker_id];
}
