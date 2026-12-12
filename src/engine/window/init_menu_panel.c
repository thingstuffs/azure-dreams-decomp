#include "common.h"
#include "m2c_compat.h"
#include "engine/menu.h"
#include "engine/menu/animated_panel.h"
#include "engine/window.h"
#include "engine/util.h"

/* Initializes resource state, resolves its size, and sets its position. */
void init_menu_panel(AnimatedMenuPanelBody *state, s32 config_id, s32 resource_id, s16 x, s16 y, s32 size) {
    struct SpritePartTexture *label;
    u16 resolved_size;
    s32 requested_size;

    init_animated_panel_elements(state);
    state->style_commands = lookup_menu_value_for_flags(config_id);
    label = func_8004DC14(resource_id, 1);
    requested_size = size;
    resolved_size = requested_size;
    state->label = label;
    requested_size = (s16)requested_size;
    if (requested_size == -1) {
        resolved_size = read_terminal_tagged_entry_value(label) + 0x20;
    }
    init_menu_record_from_template(state, state->template_buffer, resolved_size & 0xFFFF, state->flags & 1);
    state->background = state->template_buffer;
    init_menu_panel_blocks(state, x, y, (s16) resolved_size);
}
