#include "common.h"
#include "engine/window/attached_message_window.h"

#include "engine/window/message.h"
#include "engine/window.h"

/* Advance the node position's integer x by 16, clamp it to 64, and switch handlers when it exceeds 64. */
void grow_window_extent_to_limit(AttachedMessageWindowBody *window, ObjectPosition *position) {
    position->x.w.i += 16;
    if (position->x.w.i >= 65) {
        position->x.w.i = 64;
        window->handler = &fade_and_shrink_window_on_value_change;
    }
}
