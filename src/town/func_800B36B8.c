#include "town.h"
#include "engine/text.h"
#include "common.h"
#include "engine/util.h"
#include "sdk/libc.h"
#include "engine/item.h"

extern ItemCategory item_category_groups[];

/* Format and output an item's value and flag marker for supported item categories. */
void *format_item_value_and_flag_marker(void *output, DungeonItemEntry *item) {
    u8 text[0x20];
    u8 category;
    s32 category_kind;

    memset(text, 0x20, 0x20);
    text[0x1F] = 0;
    category = item->kind;
    category_kind = item_category_groups[category].name_format;
    if (category_kind == 1) {
        s8 value = item->amount;

        if (value != 0) {
            text[0xA] = (value > 0) ? 0x6B : 0x6C;
            func_8004E5A0((item->amount >= 0) ? item->amount : -item->amount,
                          2, &text[0xB]);
            remap_flagged_string_bytes(&text[0xB]);
        }
        if (item->flags & 0x40) {
            text[0xD] = 0xA;
            text[0xE] = 0x7A;
        }
    } else {
        if (category != 4) {
            return 0;
        }
        func_8004E5A0(item->amount, 2, &text[0xB]);
        remap_flagged_string_bytes(&text[0xB]);
    }
    return build_positioned_text_glyphs(output, text, 0);
}
