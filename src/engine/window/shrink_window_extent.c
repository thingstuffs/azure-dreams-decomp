#include "common.h"

#include "engine/effect.h"
#include "engine/window.h"
#include "engine/window/message.h"
#include "engine/window/attached_message_window.h"

/* Flag the parent window's record and switch handlers when the owner's speaker byte changes. */
void fade_and_shrink_window_on_value_change(AttachedMessageWindowBody *window) {
    u8 *owner = window->owner;

    if (window->speaker_id != owner[1]) {
        u8 *record_base = window->parent_window;
        s16 record_offset = window->object_id;
        (record_base + record_offset)[0x50] = 1;
        begin_fade_to_black();
        window->handler = shrink_window_extent_to_minimum;
    }
}
