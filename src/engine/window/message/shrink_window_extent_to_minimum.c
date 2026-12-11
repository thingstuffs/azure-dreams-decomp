#include "common.h"
#include "engine/window.h"
#include "engine/window/attached_message_window.h"

#include "engine/window/message.h"
#include "slus/data.h"

/* Decreases the node position's integer x by 16, clamping it to 2 and switching handlers below 2. */
void shrink_window_extent_to_minimum(AttachedMessageWindowBody *window, ObjectPosition *position) {
    u16 reduced_value;

    reduced_value = position->x.w.i - 0x10;
    position->x.w.i = reduced_value;
    if ((s16) reduced_value < 2) {
        position->x.w.i = 2;
        window->handler = &display_speaker_name_plate;
    }
}
