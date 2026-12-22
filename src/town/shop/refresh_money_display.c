#include "town/shop.h"
#include "common.h"
#include "shared/game_state.h"
#include "engine/text.h"
#include "engine/util.h"
#include "sdk/libc.h"
#include "slus.h"
#include "town/shop/floating_number_widget_g00612.h"

/* Refreshes the display with the formatted global value and its suffix. */
void refresh_money_display(FloatingNumberWidgetBody *widget) {
    u8 text[32];
    format_int_space_padded(GAME_STATE->town_money, 10, text);
    remap_flagged_string_bytes(text);
    strcat(text, town_money_display_gold_suffix_message);
    flag_optional_object_for_removal(widget->parts[2]->handler);
    widget->parts[2]->handler = build_positioned_text_glyphs(widget->text_buffer->money_text, text, 0);
}
