#include "engine/message.h"
#include "slus/data.h"

/* Consumes one message byte as the speaker and camera target slot, then takes the CD cue parameter from that slot's
 * defaults. */
void read_message_camera_target_and_cue_param(MessageWindow *window) {
    window->controller->speaker_id = *window->cursor++;
    window->controller->cd_cue_param = cd_cue_defaults_by_target_slot[window->controller->speaker_id];
}
