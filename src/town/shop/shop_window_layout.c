/* Shop window layout. */
#include "town/shop/shop_window_layout_g00610.h"
#include "town/shop.h"
#include "town/shop/item.h"
#include "town/shop/position.h"
#include "town/shop_callbacks_api.h"
#include "slus.h"
#include "town/shop/shop_record_processing_g00608.h"

/* Initialize UI resources and position five rows of display elements. */
void initialize_shop_window_layout(ShopWindow *ui) {
    s32 row;
    ShopPanelCommands *header;

    ui->widgets->window->handler = shop_window_sprite_commands;
    header = &ui->header_record;
    ui->widgets->header_panel->handler = header;
    ui->widgets->header_panel->position->y = 0x2F;
    build_shop_panel_records(header);
    position_shop_row_widgets(ui);
    initialize_scaled_entry_cursor(&ui->cursor_record, &shop_cursor_template, &ui->widgets->cursor->handler);
    row = 4;
    ui->widgets->row_highlight->handler = shop_row_highlight_commands;
    do {
        ui->widgets->rows[SHOP_ROW_ICON][row]->position->x = -0x50;
        ui->widgets->rows[SHOP_ROW_ICON][row]->position->y = 0x18 + row * 0x10;
        ui->widgets->rows[SHOP_ROW_SELECTION][row]->position->x = 0x56;
        ui->widgets->rows[SHOP_ROW_SELECTION][row]->position->y = 0x15 + row * 0x10;
        ui->widgets->rows[SHOP_ROW_NAME][row]->position->x = 0x3C;
        ui->widgets->rows[SHOP_ROW_NAME][row]->position->y = 0x88 + row * 0x10;
        ui->widgets->rows[SHOP_ROW_PRICE][row]->position->x = 0x8C;
        ui->widgets->rows[SHOP_ROW_PRICE][row]->position->y = 0x88 + row * 0x10;
        ui->widgets->rows[SHOP_ROW_ITEM_DETAILS][row]->position->x = 0x34;
        ui->widgets->rows[SHOP_ROW_ITEM_DETAILS][row]->position->y = 0x88 + row * 0x10;
        row -= 1;
    } while (row >= 0);
    position_shop_child_elements(ui);
    populate_shop_item_rows(ui);
}

/* Enable the shop window with the supplied owner, items, selection, count, page limits and price mode. Set its next
 * update to advance the opening animation. */
void initialize_shop_window_state(ShopWindow *window, ObjectNodeHeader *owner, s32 selected_entry, s32 entry_count, s32 page,
                   s32 last_page, DungeonItemEntry *items, s32 price_mode) {
    window->active = 1;
    window->selected_entry = selected_entry;
    window->entry_count = entry_count;
    window->owner = owner;
    NODE_HEADER(window)->update_callback = advance_shop_window_opening;
    window->page = page;
    window->page_limit = last_page;
    window->items = items;
    window->price_mode = price_mode;
}

/* Set the shop window's selection and page state, start its opening animation and lay out the five rows. */
void setup_shop_window(ShopWindow *window, ObjectNodeHeader *owner, s32 selected_entry, s32 entry_count,
                   s32 page, s32 last_page, DungeonItemEntry *items, s32 price_mode) {
    initialize_shop_window_state(window, owner, selected_entry, entry_count, page, last_page, items,
        price_mode);
    initialize_shop_parts(&window->links, &window->display, &window->position);
    initialize_shop_window_layout(window);
}
