#include "common.h"

#include "engine/effect.h"
#include "engine/window.h"

#include "engine/window/attached_message_window.h"

typedef void (*AttachedWindowHandler)(AttachedMessageWindowBody *, ObjectPosition *, SpriteFrameState *);

/* Unless removed, starts fading and shrinking on a close request, then runs the window's handler and updates its
 * extents. */
void dispatch_window_fade_and_update_extents(AttachedMessageWindowBody *window, ObjectPosition *position,
                                             SpriteFrameState *sprite) {
    if (unlink_window_part_when_asked(&window->head) == 0) {
        if (window->head.active != 0) {
            if (window->head.parent->child_state[window->head.index] == WINDOW_PART_CLOSE) {
                begin_fade_to_black();
                window->handler = shrink_window_and_signal_linked_record;
            }
        }
        window->handler(window, position, sprite);
        update_window_extents(&window->head.draw, position->x.w.i);
    }
}
