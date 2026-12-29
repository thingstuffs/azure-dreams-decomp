/* Shop object value format and its file-private helper. */
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "town/shop/item.h"
#include "engine/resource.h"
#include "engine/text.h"
#include "engine/util.h"
#include "engine/item.h"
#include "sdk/libc.h"
#include "shared/item_ids.h"
#include "shared/sprite_part_command.h"
#include "slus/display_commands.h"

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
            return 0;
        }
        format_int_space_padded(item->amount, 2, &text[0xB]);
        convert_string_digits_to_small_glyphs(&text[0xB]);
    }
    return build_positioned_text_glyphs(output, text, 0);
}

/* Allocates an item text object and marks it for removal if value formatting fails. */
void *allocate_and_initialize_shop_object(DungeonItemEntry *item) {
    void *allocated_object;
    void *result_object;

    allocated_object = allocate_node_body(0x100);
    result_object = allocated_object;
    if (allocated_object != 0) {
        result_object = allocated_object;
        if (format_item_value_and_flag_marker(allocated_object, item) == 0) {
            flag_object_for_removal(allocated_object);
            result_object = 0;
        }
    }
    return result_object;
}
