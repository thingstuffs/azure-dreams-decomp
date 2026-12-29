#include "common.h"
#include "engine/window.h"
#include "engine/window/attached_message_window.h"

#include "slus/data.h"

void install_speaker_name_plate_handler(AttachedMessageWindowBody *window) {
    window->handler = &display_speaker_name_plate;
}
