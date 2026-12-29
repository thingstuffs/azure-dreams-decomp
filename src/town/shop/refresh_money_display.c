#include "town/shop.h"
#include "common.h"
#include "shared/game_state.h"
#include "engine/text.h"
#include "engine/util.h"
#include "sdk/libc.h"
#include "slus.h"
#include "town/shop/floating_number_widget_g00612.h"

/* Replaces the money widget's amount text with the current town money, ten wide, followed by the gold suffix. */
void refresh_money_display(FloatingNumberWidgetBody *widget) {
    u8 text[32];
    format_int_space_padded(GAME_STATE->town_money, 10, text);
    convert_string_digits_to_small_glyphs(text);
    strcat(text, town_money_display_gold_suffix_message);
    flag_optional_object_for_removal(widget->parts[MONEY_WIDGET_AMOUNT]->handler);
    widget->parts[MONEY_WIDGET_AMOUNT]->handler = build_positioned_text_glyphs(widget->text_buffer->money_text, text,
                                                                               GLYPH_BASE_STYLE);
}
