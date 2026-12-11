#include "common.h"

#include "engine/script/vm.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"

/*
 * Marks the selected menu buffer byte 0xFF and installs noop_after_menu_slot_release as the
 * callback.
 */
void mark_menu_slot_used(WindowOverlayBody *state) {
    u8 *buffer;
    s16 byte_offset;

    buffer = state->parent;
    byte_offset = state->index;
    *(buffer + byte_offset + 0x50) = 0xFF;
    state->handler = noop_after_menu_slot_release;
}
