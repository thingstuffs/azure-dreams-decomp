#include "common.h"

#include "engine/script/vm.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"

/* Signals the parent window that this overlay is done and leaves the overlay idle.
 */
void signal_window_close_to_parent(WindowOverlayBody *overlay) {
    overlay->head.parent->finished[overlay->head.index] = WINDOW_CHILD_REQUEST_CLOSE;
    overlay->handler = noop_after_menu_slot_release;
}
