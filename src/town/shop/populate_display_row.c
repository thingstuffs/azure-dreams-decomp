#include "common.h"
#include "engine/item.h"
#include "engine/menu.h"
#include "town/shop.h"
#include "town/shop/position.h"
#include "town/shop/stat_display.h"
#include "engine/text.h"
#include "town/shop/object.h"



/* Populate and position a display row from an entry. */
void populate_display_row(DungeonItemEntry *item, ItemMenuPart **parts, s32 row)
{
    u8 amount_text[16];
    s32 text_style[2];
    s32 row_offset;
    s32 text_y;
    const char *item_text;
    s32 *style_out;

    style_out = text_style;
    item_text = get_item_label_and_text_style(item, style_out);
    row_offset = row * 0x10;
    text_y = row_offset + 0xD8;
    set_display_entry_text_and_position(parts[row + MONSTER_PANEL_DETAIL_NAME_BASE], item_text, text_style[0], 0x58,
                                        text_y);
    set_menu_part_text_at(parts[row + MONSTER_PANEL_DETAIL_VALUE_BASE],
                  format_optional_signed_value(item, amount_text), GLYPH_BASE_STYLE, 0xA0, text_y);
    parts[row + MONSTER_PANEL_DETAIL_ICON_BASE]->handler = lookup_item_category_mapped_value(
        item->kind, item->subtype);
    parts[row + MONSTER_PANEL_DETAIL_ICON_BASE]->position->x = -0x30;
    parts[row + MONSTER_PANEL_DETAIL_ICON_BASE]->position->y =
        (row_offset + 0x66);
}

