#include "common.h"

#include "engine/script/vm.h"

#include "engine/window/attached_message_window.h"

/* Lowers the window's X by 32; when it falls below 2 it stays at 2 and the parent is told that the window is
 * closed. */
void shrink_window_and_signal_linked_record(AttachedMessageWindowBody *window, ObjectPosition *position,
                                            SpriteFrameState *sprite) {
    position->x.w.i -= 32;
    if (position->x.w.i < 2) {
        position->x.w.i = 2;
        window->handler = noop_after_window_shrink;
        window->head.parent->finished[window->head.index] = WINDOW_CHILD_SIGNALED;
    }
}
