#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "slus/runtime_directory.h"
#include "shared/item_ids.h"
#include "shared/entity.h"
#include "shared/sprite_part_command.h"
#include "engine/item.h"
#include "engine/text.h"
#include "engine/util.h"
#include "sdk/libc.h"

/* Formats and displays item modifiers and status markers. */
s32 format_item_name(SpritePartTexture *glyphs, DungeonItemEntry *item)
{
    u8 text[0x20];
    s32 category;
    s32 kind;

    memset(text, 0x20, 0x20);
    text[0x1F] = 0;

    if ((runtime_dispatch_mode_alias[0] == 2) && (get_item_category_flags(item) != 0)) {
        return 0;
    }

    category = item->kind;
    kind = itemCategoryTable[category].name_format;
    if (kind >= 4) {
        return 0;
    }

    if (kind == 3) {
        s32 subtype = item->flags & FAMILIAR_RECORD_MASK;
        if ((subtype < 0x14) && (runtime_dispatch_mode_alias[0] != 1)) {
            ActorRecord *entry = resolve_familiar_slot_value(subtype);
            if (entry->hp == 0) {
                text[0] = 0x7A;
            }
        }
    }
    else {
        if (item->kind == ITEM_KIND_EGG) {
            if (runtime_dispatch_mode_alias[0] != 1) {
                format_int_space_padded(0x64 - item->amount, 3, &text[9]);
                remap_flagged_string_bytes(&text[9]);
                text[0xC] = 0xA;
                text[0xD] = 9;
                text[0xE] = 0x39;
                text[0x12] = 0x25;
            }
        }
        else if (item->kind == ITEM_KIND_BALL) {
            format_int_space_padded(item->amount, 2, &text[0xB]);
            remap_flagged_string_bytes(&text[0xB]);
        }
        else if (item->kind == ITEM_KIND_COIN) {
            format_int_space_padded(get_scaled_byte_value(item), 5, &text[6]);
            remap_flagged_string_bytes(&text[6]);
            text[0xB] = 0xA;
            text[0xC] = 9;
            text[0xD] = 0x39;
            text[0x10] = 0x47;
        }
        else if (kind == 1) {
            s8 modifier = item->amount;
            if (modifier != 0) {
                text[0xA] = (modifier > 0) ? (0x6B) : (0x6C);
                format_int_space_padded((item->amount >= 0) ? item->amount : (-item->amount), 2, &text[0xB]);
                remap_flagged_string_bytes(&text[0xB]);
            }
        }

        if (kind == 1) {
            if (item->flags & ITEM_CURSED) {
                text[0xD] = 0xA;
                text[0xE] = 0x7A;
            }
            if (item->flags & ITEM_IN_USE) {
                text[0] = 0x79;
            }
        }
    }

    return build_positioned_text_glyphs(glyphs, text, 0);
}
