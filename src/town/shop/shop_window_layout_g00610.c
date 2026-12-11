/* Shop window layout. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800B3A28, CL:town/func_800B3C30. */
#include "town/shop/shop_window_layout_g00610.h"
#include "town/shop.h"
#include "town/shop/item.h"
#include "town/shop/position.h"
#include "town/shop_callbacks_api.h"
#include "slus.h"
#include "town/shop/shop_record_processing_g00608.h"


/* Initialize UI resources and position five rows of display elements. */
void initialize_shop_window_layout(ShopWindow *ui) {
    s32 lower_y;
    s32 left_y;
    s32 right_y;
    s32 row_offset;
    s32 row;
    void *header;
    ShopWindowWidgets *row_widgets;

    ui->widgets->unk_00->handler = &shop_window_sprite_commands;
    header = ui->header_record;
    ui->widgets->record_widget->handler = header;
    ui->widgets->record_widget->position->y = 0x2F;
    build_shop_panel_records(header);
    position_shop_row_widgets(ui);
    initialize_scaled_entry_cursor(&ui->cursor_record, &shop_cursor_template, (int *)&ui->widgets->cursor->handler);
    row = 4;
    lower_y = 0xC8;
    right_y = 0x55;
    left_y = 0x58;
    ui->widgets->row_highlight->handler = &shop_row_highlight_commands;
    do {
        row_offset = row * 4;
        row_widgets = row_offset + (s32)ui->widgets;
        row_widgets->rows[0][0]->position->x = -0x50;
        row_widgets = row_offset + (s32)ui->widgets;
        row_widgets->rows[0][0]->position->y = left_y;
        row_widgets = row_offset + (s32)ui->widgets;
        row_widgets->rows[1][0]->position->x = 0x56;
        row_widgets = row_offset + (s32)ui->widgets;
        row_widgets->rows[1][0]->position->y = right_y;
        row_widgets = row_offset + (s32)ui->widgets;
        row_widgets->rows[2][0]->position->x = 0x3C;
        row_widgets = row_offset + (s32)ui->widgets;
        row_widgets->rows[2][0]->position->y = lower_y;
        row_widgets = row_offset + (s32)ui->widgets;
        row_widgets->rows[3][0]->position->x = 0x8C;
        row_widgets = row_offset + (s32)ui->widgets;
        row_widgets->rows[3][0]->position->y = lower_y;
        row_widgets = row_offset + (s32)ui->widgets;
        row_widgets->rows[4][0]->position->x = 0x34;
        row -= 1;
        left_y -= 0x10;
        right_y -= 0x10;
        row_offset += (s32)ui->widgets;
        row_widgets = row_offset;
        row_widgets->rows[4][0]->position->y = lower_y;
        lower_y -= 0x10;
    } while (row >= 0);
    position_shop_child_elements(ui);
    populate_shop_item_rows(ui);
}

/* Stores the supplied shop subrecord values, enables it, and installs its update callback. */
void initialize_shop_window_state(void *record_data, ObjectNodeHeader *owner, s32 value_08, s32 value_0c, s32 value_10,
                   s32 value_14, DungeonItemEntry *items, s32 value_18) {
    ShopWindow *r = (ShopWindow *)record_data;
    r->active = 1;
    r->selected_entry = value_08;
    r->entry_count = value_0c;
    r->owner = owner;
    NODE_HEADER(r)->update_callback = increase_shop_subrecord_value;
    r->page = value_10;
    r->page_limit = value_14;
    r->items = items;
    r->price_mode = value_18;
}

/* Configure the object, update its embedded records, and finalize it. */
void setup_shop_window(ShopWindow *object, ObjectNodeHeader *owner, s32 setup_value_2, s32 setup_value_3,
                   s32 setup_value_4, s32 setup_value_5, DungeonItemEntry *items, s32 setup_value_7) {
    initialize_shop_window_state(object, owner, setup_value_2, setup_value_3, setup_value_4, setup_value_5, items,
        setup_value_7);
    initialize_shop_parts(&object->links, &object->display, &object->position);
    initialize_shop_window_layout(object);
}
