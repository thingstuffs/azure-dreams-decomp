#include "common.h"
#include "engine/menu.h"
#include "engine/menu/animated_panel.h"
#include "engine/text.h"
#include "engine/window.h"
#include "engine/util.h"

/* Build and position the styled panel and label. For width -1, use the last glyph's x offset plus 160, or 32 for no
 * label. */
void init_menu_panel(AnimatedMenuPanelBody *panel, s32 style_flags, const char *label_text, s16 x, s16 y, s32 size) {
    struct SpritePartTexture *label;
    u16 resolved_size;
    s32 requested_size;

    init_animated_panel_elements(panel);
    panel->style_commands = find_panel_style_commands(style_flags);
    label = create_label_glyph_entries(label_text, GLYPH_LABEL_STYLE);
    requested_size = size;
    resolved_size = requested_size;
    panel->label = label;
    requested_size = (s16)requested_size;
    if (requested_size == -1) {
        resolved_size = read_terminal_tagged_entry_value(label) + 0x20;
    }
    init_menu_record_from_template(panel, panel->template_buffer, resolved_size, panel->flags & 1);
    panel->background = panel->template_buffer;
    init_menu_panel_blocks(panel, x, y, resolved_size);
}
