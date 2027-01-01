#include "common.h"
#include "sdk/libc.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_ids.h"
#include "shared/sprite_part_command.h"
#include "engine/item.h"
#include "engine/menu.h"
#include "engine/resource.h"
#include "engine/text.h"
#include "engine/util.h"
#include "slus.h"
#include "slus/display_commands.h"
#include "town/shop.h"
#include "town/shop/item.h"
#include "town/shop/shop_window_layout.h"
#include "town/shop/state.h"

/* The item rows of the shop window: icon, name, price and an item's own values.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc, and those that others
 * call are called only from near by. */

/* Builds the glyphs of an equipment bonus and curse mark or a ball's amount; returns 0 for other kinds or if there are
 * no glyphs.
 */
static CommandSlot *format_item_value_and_flag_marker(SpritePartTexture *output, DungeonItemEntry *item) {
    u8 text[0x20];
    u8 category;
    s32 name_format;

    memset(text, ' ', 0x20);
    text[0x1F] = 0;
    category = item->kind;
    name_format = item_category_groups[category].name_format;
    if (name_format == ITEM_FORMAT_EQUIPMENT) {
        s8 amount = item->amount;

        if (amount != 0) {
            text[0xA] = (amount > 0) ? GLYPH_SMALL_PLUS : GLYPH_SMALL_MINUS;
            format_int_space_padded((item->amount >= 0) ? item->amount : -item->amount,
                                    2, &text[0xB]);
            convert_string_digits_to_small_glyphs(&text[0xB]);
        }
        if (item->flags & ITEM_CURSED) {
            text[0xD] = '\n';
            text[0xE] = GLYPH_BAD_MARK;
        }
    } else {
        if (category != ITEM_KIND_BALL) {
            return NULL;
        }
        format_int_space_padded(item->amount, 2, &text[0xB]);
        convert_string_digits_to_small_glyphs(&text[0xB]);
    }
    return build_positioned_text_glyphs(output, text, GLYPH_BASE_STYLE);
}

/* Allocates an item text object and marks it for removal if value formatting fails. */
SpritePartTexture *create_shop_item_text(DungeonItemEntry *item) {
    SpritePartTexture *allocated_object;
    SpritePartTexture *result_object;

    allocated_object = alloc_node_body(0x100);
    result_object = allocated_object;
    if (allocated_object != NULL) {
        result_object = allocated_object;
        if (format_item_value_and_flag_marker(allocated_object, item) == NULL) {
            flag_object_for_removal(allocated_object);
            result_object = NULL;
        }
    }
    return result_object;
}

/* Return whether a shop row shows a price: 0 for the pay button and for a meal with flag 8 set, else 1. */
s32 check_shop_entry_type_and_flags(DungeonItemEntry *item) {
    u8 item_kind;

    item_kind = item->kind;
    if (item_kind == ITEM_KIND_SHOP_BUTTON) {
        return 0;
    }
    if (item_kind == ITEM_KIND_MEAL) {
        if (item->flags & 8) {
            return 0;
        }
    }
    return 1;
}

/* Populate up to five shop item rows with item details and buy or sell prices. */
void populate_shop_item_rows(ShopWindow *ctx) {
    char price_text[32];
    s32 text_style;
    s32 price;
    s32 item_index;
    s32 row;
    void *widget_data;

    reset_five_shop_slots(ctx);
    row = 0;
    item_index = ctx->page * 5;
    while (row < 5 && item_index < ctx->entry_count) {
        ctx->widgets->rows[SHOP_ROW_ICON][row]->handler =
            get_item_icon(ctx->items[item_index].kind, ctx->items[item_index].subtype);
        widget_data =
            create_label_glyph_entries(get_item_label_and_text_style(&ctx->items[item_index], &text_style), text_style);
        ctx->widgets->rows[SHOP_ROW_NAME][row]->handler = widget_data;
        if (check_shop_entry_type_and_flags(&ctx->items[item_index]) != 0) {
            if (ctx->price_mode == SHOP_PRICE_BUY) {
                price = get_item_buy_money(&ctx->items[item_index]);
            } else {
                price = get_item_sell_money(&ctx->items[item_index]);
            }
            format_int_space_padded(price, 8, price_text);
            convert_string_digits_to_small_glyphs(price_text);
            strcat(price_text, shop_price_suffix_text);
            widget_data = alloc_parsed_string(price_text, GLYPH_BASE_STYLE);
            ctx->widgets->rows[SHOP_ROW_PRICE][row]->handler = widget_data;
        }
        ctx->widgets->rows[SHOP_ROW_ITEM_DETAILS][row]->handler =
            create_shop_item_text(&ctx->items[item_index]);
        row += 1;
        item_index += 1;
    }
    update_shop_page_edge_flags(ctx);
    update_current_shop_page(ctx);
}
