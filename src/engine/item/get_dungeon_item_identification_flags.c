#include "common.h"
#include "slus/runtime_directory.h"
#include "shared/item_ids.h"
#include "shared/dungeon_item_entries.h"

#include "engine/item.h"
#include "engine/item/category_tables_data.h"

/* Return the identification flags for the item's category in the dungeon, or zero outside it. Balls can report both
 * an unknown name and an unidentified item. */
s32 get_dungeon_item_identification_flags(DungeonItemEntry *item) {
    ItemCategory *categories;
    ItemCategory *category;
    s32 item_flags;
    u8 kind;
    s32 record_flags;
    u16 category_id;
    if (runtime_dispatch_mode_alias[0] != SCENE_CATEGORY_DUNGEON) {
        return 0;
    }
    kind = item->kind;
    if (kind == ITEM_KIND_BALL) {
        item_flags = (item_category_tables[0][item->subtype].flags & ITEM_NAME_UNKNOWN) ? ITEM_NAME_UNKNOWN : 0;
        if (item->flags & ITEM_UNIDENTIFIED) {
            item_flags |= ITEM_UNIDENTIFIED;
        }
        return item_flags;
    }
    if (kind >= ITEM_KIND_SWORD && kind <= ITEM_KIND_SHIELD) {
        return item->flags & ITEM_UNIDENTIFIED;
    }
    categories = itemCategoryTable;
    category_id = item->kind;
    category = &categories[category_id];
    if (category->record_format != 0) {
        return 0;
    }
    record_flags = category->records.full[item->subtype].flags;
    record_flags &= ITEM_NAME_UNKNOWN;
    record_flags <<= 16;
    record_flags >>= 16;
    return record_flags;
}
