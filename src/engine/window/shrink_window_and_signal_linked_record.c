#include "common.h"

#include "engine/effect.h"
#include "engine/window.h"

#include "engine/window/attached_message_window.h"

typedef void (*AttachedWindowHandler)(AttachedMessageWindowBody *, ObjectPosition *, SpriteFrameState *);

/* Each attached-window update forwards the node position and sprite to its current handler. */
void dispatch_window_fade_and_update_extents(AttachedMessageWindowBody *window, ObjectPosition *position, SpriteFrameState *sprite) {
    if (unlink_cursor_when_finished(&window->draw.render) == 0) {
        if (window->active != 0) {
            if (window->parent_window->child_state[window->object_id] == 0xFE) {
                begin_fade_to_black();
                window->handler = shrink_window_and_signal_linked_record;
            }
        }
        window->handler(window, position, sprite);
        update_window_extents(&window->draw, position->x.w.i);
    }
}
