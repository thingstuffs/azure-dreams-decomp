#include "common.h"
#include "engine/item.h"
#include "dungeon/menu/state.h"
#include "shared/dungeon_item_entries.h"
#include "sdk/libc.h"

/* Sets item data from the supplied pointer or a lookup, copying fallback text when needed. */
void set_item_data_from_lookup(ItemViewBody *result, ItemViewDescriptor *item, char *data)
{
    char *item_data;

    if (data != 0) {
        result->item_text = data;
        return;
    }

    if (item->category == 19) {
        s32 data_addr;

        data_addr = resolve_item_record_slot_value((DungeonItemEntry *)item) + 52;
        item_data = (char *)(unsigned long)data_addr;
    } else {
        ItemDataSlotRecord *slot = get_item_data_record(item->category, item->index);

        item_data = slot != 0 ? slot->bytes : 0;
        if (slot == 0) {
            ItemRecord *records = itemCategoryTable[item->category].records;
            result->fallback_text = records[item->index].data;
            item_data = get_or_create_item_data(item->category, item->index);
            result->item_text = item_data;
            strncpy(item_data, result->fallback_text, 12);
            return;
        }
    }

    result->item_text = item_data;
}
