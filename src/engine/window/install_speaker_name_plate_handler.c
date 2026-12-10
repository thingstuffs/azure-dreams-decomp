#include "common.h"
#include "engine/window.h"
#include "engine/window/attached_message_window.h"
#include "m2c_compat.h"

#include "slus/data.h"

/* Set the object's function pointer to display_speaker_name_plate. */
void install_speaker_name_plate_handler(AttachedMessageWindowBody *window) {
    window->handler = &display_speaker_name_plate;
}
