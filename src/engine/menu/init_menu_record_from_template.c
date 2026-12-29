#include "common.h"
#include "engine/menu/animated_panel.h"
#include "engine/menu.h"

/* Copies the default template and fills five byte pairs with the value and its negated half. */
void init_menu_record_from_template(AnimatedMenuPanelBody *panel, Template96 *dst, u32 width_or_left, u32 unused_word) {
    u32 half_width;

    *dst = menu_record_default_template;
    half_width = (width_or_left & 0xFFFF) >> 1;

    dst->background_commands[0x0A] = width_or_left;
    dst->background_commands[0x16] = width_or_left;
    dst->background_commands[0x22] = width_or_left;
    dst->background_commands[0x3A] = width_or_left;
    dst->background_commands[0x46] = width_or_left;

    width_or_left = -half_width;
    dst->background_commands[0x02] = width_or_left;
    dst->background_commands[0x0E] = width_or_left;
    dst->background_commands[0x1A] = width_or_left;
    dst->background_commands[0x32] = width_or_left;
    dst->background_commands[0x3E] = width_or_left;
}
