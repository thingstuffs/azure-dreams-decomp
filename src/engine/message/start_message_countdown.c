#include "engine/message.h"

/* Read the speaker slot and its cue parameter, then start a five-tick wait. */
void start_message_countdown(MessageWindow *window) {
    read_message_camera_target_and_cue_param(window);
    window->countdown = 5;
    window->message_handler = decrement_countdown_and_switch_b;
}
