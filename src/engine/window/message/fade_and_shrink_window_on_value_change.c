#include "common.h"

#include "engine/effect.h"
#include "engine/window.h"
#include "engine/window/message.h"
#include "engine/window/attached_message_window.h"

/* Flag the parent window's record and switch handlers when the owner's speaker byte changes. */
void fade_and_shrink_window_on_value_change(AttachedMessageWindowBody *window) {
    if (window->speaker_id != window->owner->speaker_id) {
        window->head.parent->finished[window->head.index] = WINDOW_CHILD_SIGNALED;
        begin_fade_to_black();
        window->handler = shrink_window_extent_to_minimum;
    }
}
