#include "common.h"

#include "engine/script/vm.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"

/*
 * Marks the selected menu buffer byte 0xFF and installs noop_after_menu_slot_release as the
 * callback.
 */
void signal_window_close_to_parent(WindowOverlayBody *overlay) {
    overlay->head.parent->finished[overlay->head.index] = 0xFF;
    overlay->handler = noop_after_menu_slot_release;
}
