#include "common.h"
#include "slus/runtime_directory.h"
#include "shared/item_ids.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity.h"
#include "shared/game_state.h"

#include "engine/item.h"
/* Select item data by category and state, and report its mode. */
const char *select_item_data(DungeonItemEntry *item, s32 *out_mode)
{
    s32 item_flags;
    ItemCategory *categories;
    ItemCategory *category;
    const char *item_text;
    u8 kind;
    *out_mode = 0;
    if (runtime_dispatch_mode_alias[0] != 1) {
        if (item->kind == ITEM_KIND_FAMILIAR) {
            item_text = resolve_item_record_slot_value(item)->name;
        }
        else {
            item_flags = get_item_category_flags(item);
            if (item_flags != 0) {
                kind = item->kind;
                if ((((u32) (kind - ITEM_KIND_SWORD)) < 3U) || ((kind == ITEM_KIND_BALL) && ((item_flags & 0x400) == 0))) {
                    item_text =
                        ((ItemRecord *) itemCategoryTable[item->kind].records)[item->subtype].text_04;
                }
                else {
                    item_text =
                        ((ItemRecord *) itemCategoryTable[item->kind].records)[item->subtype].data;
                }
                *out_mode = 4;
            }
            else {
                categories = itemCategoryTable;
                category = categories + item->kind;
                item_text = (category->record_format == 0)
                    ? (((ItemRecord *) category->records)[item->subtype].text_04)
                    : (((ShortItemRecord *)category->records)[item->subtype].text_04);
            }
        }
    }
    else
        if (item->kind == ITEM_KIND_FAMILIAR) {
            item_text = GAME_STATE->item_monsters[item->flags & 0x1F].name;
        }
    else {
        ItemCategory *category_table;
        if (item->kind == 0x16) {
            *out_mode = 7;
        }
        category_table = itemCategoryTable;
        category = category_table + item->kind;
        item_text = (category->record_format == 0)
            ? (((ItemRecord *) category->records)[item->subtype].text_04)
            : (((ShortItemRecord *)category->records)[item->subtype].text_04);
    }
    return item_text;
}
