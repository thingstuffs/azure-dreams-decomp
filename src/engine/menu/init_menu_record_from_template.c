#include "common.h"
#include "engine/menu/animated_panel.h"
#include "engine/menu.h"

typedef struct {
    u32 words[4];
} Copy16;

/* Copies the default template and fills five byte pairs with the value and its negated half. */
void init_menu_record_from_template(AnimatedMenuPanelBody *panel, Template96 *dst, u32 value, u32 unused_word) {
    u32 half_value;

    *dst = menu_record_default_template;
    half_value = (value & 0xFFFF) >> 1;

    dst->bytes[0x0A] = value;
    dst->bytes[0x16] = value;
    dst->bytes[0x22] = value;
    dst->bytes[0x3A] = value;
    dst->bytes[0x46] = value;

    value = -half_value;
    dst->bytes[0x02] = value;
    dst->bytes[0x0E] = value;
    dst->bytes[0x1A] = value;
    dst->bytes[0x32] = value;
    dst->bytes[0x3E] = value;
}
