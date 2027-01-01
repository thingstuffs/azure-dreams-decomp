#include "common.h"
#include "engine/menu/animated_panel.h"
#include "engine/menu.h"

/* Copies the default template and fills five byte pairs with the value and its negated half. */
void init_menu_record_from_template(AnimatedMenuPanelBody *panel, Template96 *dst, u32 width_or_left, u32 unused_word) {
    u32 half_width;

    *dst = menu_record_default_template;
    half_width = (width_or_left & 0xFFFF) >> 1;

    dst->outline[0].width = width_or_left;
    dst->outline[1].width = width_or_left;
    dst->fill[0].width = width_or_left;
    dst->fill[2].width = width_or_left;
    dst->fill[3].width = width_or_left;

    width_or_left = -half_width;
    dst->outline[0].x = width_or_left;
    dst->outline[1].x = width_or_left;
    dst->fill[0].x = width_or_left;
    dst->fill[2].x = width_or_left;
    dst->fill[3].x = width_or_left;
}
