#include "common.h"
#include "engine/menu/animated_panel.h"
#include "engine/menu.h"

/* Copies the default template and fills five byte pairs with the value and its negated half. */
void init_menu_record_from_template(AnimatedMenuPanelBody *panel, Template96 *dst, u32 width_or_left, u32 unused_word) {
    u32 half_width;

    *dst = menu_record_default_template;
    half_width = (width_or_left & 0xFFFF) >> 1;

    dst->background_commands[0].width = width_or_left;
    dst->background_commands[1].width = width_or_left;
    dst->background_commands[2].width = width_or_left;
    dst->background_commands[4].width = width_or_left;
    dst->background_commands[5].width = width_or_left;

    width_or_left = -half_width;
    dst->background_commands[0].x_bits = width_or_left;
    dst->background_commands[1].x_bits = width_or_left;
    dst->background_commands[2].x_bits = width_or_left;
    dst->background_commands[4].x_bits = width_or_left;
    dst->background_commands[5].x_bits = width_or_left;
}
