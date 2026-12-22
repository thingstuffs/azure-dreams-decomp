#include "common.h"

#include "engine/script/vm.h"

#include "engine/window/attached_message_window.h"

/* Decreases value by 0x20, clamps it to 2, and updates the callback and data flag at the lower limit. */
void shrink_window_and_signal_linked_record(AttachedMessageWindowBody *window, ObjectPosition *position, SpriteFrameState *sprite) {
    position->x.w.i -= 0x20;
    if (position->x.w.i < 2) {
        position->x.w.i = 2;
        window->handler = noop_after_window_shrink;
        window->parent_window->finished[window->object_id] = 1;
    }
}
