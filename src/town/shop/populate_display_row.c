#include "common.h"
#include "engine/item.h"
#include "engine/menu.h"
#include "town/shop.h"
#include "town/shop/position.h"
#include "town/shop/stat_display.h"



/* Populate and position a display row from an entry. */
void populate_display_row(DungeonItemEntry *item, ItemMenuPart **parts, s32 row)
{
    u8 detail_info[16];
    s32 entry_info[2];
    s32 row_offset;
    s32 text_y;
    const char *entry_value;
    s32 *info_out;

    info_out = entry_info;
    entry_value = select_item_data(item, info_out);
    row_offset = row * 0x10;
    text_y = row_offset + 0xD8;
    set_display_entry_text_and_position(parts[row + 8], entry_value, entry_info[0], 0x58, text_y);
    set_storage_entry_text(parts[row + 11],
                  format_optional_signed_value(item, detail_info), 0, 0xA0, text_y);
    parts[row + 14]->handler = lookup_item_category_mapped_value(
        item->kind, item->subtype);
    parts[row + 14]->position->x = -0x30;
    parts[row + 14]->position->y =
        (row_offset + 0x66);
}

