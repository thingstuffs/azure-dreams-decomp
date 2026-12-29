#include "common.h"
#include "town/shop/shop_window_layout_g00610.h"
#include "sdk/libc.h"
#include "engine/item.h"
#include "engine/menu.h"
#include "engine/text.h"
#include "engine/util.h"
#include "slus.h"
#include "town/shop.h"
#include "town/shop/item.h"
#include "town/shop/state.h"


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
        ctx->widgets->rows[SHOP_ROW_ICON][row]->handler = lookup_item_category_mapped_value(ctx->items[item_index].kind, ctx->items[item_index].subtype);
        widget_data = create_label_glyph_entries(get_item_label_and_text_style(&ctx->items[item_index], &text_style), text_style);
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
            allocate_and_initialize_shop_object(&ctx->items[item_index]);
        row += 1;
        item_index += 1;
    }
    update_shop_page_edge_flags(ctx);
    update_current_shop_page(ctx);
}
