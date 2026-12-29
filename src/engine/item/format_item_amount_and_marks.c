#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "slus/runtime_directory.h"
#include "shared/item_ids.h"
#include "shared/entity.h"
#include "shared/sprite_part_command.h"
#include "slus/display_commands.h"
#include "engine/item.h"
#include "engine/text.h"
#include "engine/util.h"
#include "sdk/libc.h"

/* The temporary text for item amounts and status marks includes a terminating byte. */
enum ItemModifierBuffer {
    /* Reserve the modifier string and fill it with spaces before placing digits and marks */
    ITEM_MODIFIER_TEXT_BYTES = 0x20,
};

/* Builds the text glyphs for an item's amount, percent, gold, plus or minus and status marks. Returns 0 for items
 * that get none. */
CommandSlot *format_item_amount_and_marks(SpritePartTexture *glyphs, DungeonItemEntry *item)
{
    u8 text[ITEM_MODIFIER_TEXT_BYTES];
    s32 category;
    s32 name_format;

    memset(text, ' ', ITEM_MODIFIER_TEXT_BYTES);
    text[0x1F] = 0;

    if ((runtime_dispatch_mode_alias[0] == SCENE_CATEGORY_DUNGEON) && (get_dungeon_item_identification_flags(item) != 0)) {
        return 0;
    }

    category = item->kind;
    name_format = itemCategoryTable[category].name_format;
    if (name_format >= ITEM_FORMAT_TRAP) {
        return 0;
    }

    if (name_format == ITEM_FORMAT_FAMILIAR) {
        s32 familiar_slot = item->flags & FAMILIAR_RECORD_MASK;
        if ((familiar_slot < FAMILIAR_RECORD_COUNT) && (runtime_dispatch_mode_alias[0] != SCENE_CATEGORY_TOWN)) {
            ActorRecord *entry = resolve_familiar_slot_value(familiar_slot);
            if (entry->creature.hp == 0) {
                text[0] = GLYPH_BAD_MARK;
            }
        }
    }
    else {
        if (item->kind == ITEM_KIND_EGG) {
            if (runtime_dispatch_mode_alias[0] != SCENE_CATEGORY_TOWN) {
                format_int_space_padded(0x64 - item->amount, 3, &text[9]);
                convert_string_digits_to_small_glyphs(&text[9]);
                text[0xC] = '\n';
                text[0xD] = '\t';
                text[0xE] = '9';
                text[0x12] = '%';
            }
        }
        else if (item->kind == ITEM_KIND_BALL) {
            format_int_space_padded(item->amount, 2, &text[0xB]);
            convert_string_digits_to_small_glyphs(&text[0xB]);
        }
        else if (item->kind == ITEM_KIND_COIN) {
            format_int_space_padded(get_coin_value(item), 5, &text[6]);
            convert_string_digits_to_small_glyphs(&text[6]);
            text[0xB] = '\n';
            text[0xC] = '\t';
            text[0xD] = '9';
            text[0x10] = 'G';
        }
        else if (name_format == ITEM_FORMAT_EQUIPMENT) {
            s8 modifier = item->amount;
            if (modifier != 0) {
                text[0xA] = (modifier > 0) ? GLYPH_SMALL_PLUS : GLYPH_SMALL_MINUS;
                format_int_space_padded((item->amount >= 0) ? item->amount : (-item->amount), 2, &text[0xB]);
                convert_string_digits_to_small_glyphs(&text[0xB]);
            }
        }

        if (name_format == ITEM_FORMAT_EQUIPMENT) {
            if (item->flags & ITEM_CURSED) {
                text[0xD] = '\n';
                text[0xE] = GLYPH_BAD_MARK;
            }
            if (item->flags & ITEM_IN_USE) {
                text[0] = GLYPH_ITEM_IN_USE;
            }
        }
    }

    return build_positioned_text_glyphs(glyphs, text, GLYPH_BASE_STYLE);
}
