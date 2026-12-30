#include "common.h"
#include "slus/runtime_directory.h"
#include "shared/item_ids.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity.h"
#include "shared/game_state.h"

#include "engine/item.h"
#include "engine/text.h"

/* Species records share the twenty-byte item-category layout. ID zero is a
 * special sentinel. */
const char *monster_get_species_name_text(int index) {
    ItemRecord *entries = monster_species_table[0];
    return entries[index].name;
}

/* Returns the item's name or the familiar's own name; *out_mode is 4 in the dungeon for an item with category flags,
 * 7 for a shop button in town, else 0. */
const char *get_item_label_and_text_style(DungeonItemEntry *item, s32 *out_mode) {
    s32 item_flags;
    ItemCategory *categories;
    ItemCategory *category;
    const char *item_text;
    u8 kind;
    *out_mode = GLYPH_BASE_STYLE;
    if (runtime_dispatch_mode_alias[0] != SCENE_CATEGORY_TOWN) {
        if (item->kind == ITEM_KIND_FAMILIAR) {
            item_text = get_familiar_item_actor(item)->creature.name;
        }
        else {
            item_flags = get_dungeon_item_identification_flags(item);
            if (item_flags != 0) {
                kind = item->kind;
                if ((((u32) (kind - ITEM_KIND_SWORD)) < 3U) || ((kind == ITEM_KIND_BALL) && ((item_flags & ITEM_NAME_UNKNOWN) == 0))) {
                    item_text =
                        itemCategoryTable[item->kind].records.full[item->subtype].name;
                }
                else {
                    item_text =
                        itemCategoryTable[item->kind].records.full[item->subtype].unidentified_name;
                }
                *out_mode = GLYPH_IDENTIFICATION_STYLE;
            }
            else {
                categories = itemCategoryTable;
                category = categories + item->kind;
                item_text = (category->record_format == 0)
                    ? category->records.full[item->subtype].name
                    : category->records.brief[item->subtype].name;
            }
        }
    }
    else
        if (item->kind == ITEM_KIND_FAMILIAR) {
            item_text = GAME_STATE->item_monsters[item->flags & FAMILIAR_RECORD_MASK].name;
        }
        else {
            ItemCategory *category_table;
            if (item->kind == ITEM_KIND_SHOP_BUTTON) {
                *out_mode = GLYPH_SHOP_BUTTON_STYLE;
            }
            category_table = itemCategoryTable;
            category = category_table + item->kind;
            item_text = (category->record_format == 0)
                ? category->records.full[item->subtype].name
                : category->records.brief[item->subtype].name;
        }
    return item_text;
}
