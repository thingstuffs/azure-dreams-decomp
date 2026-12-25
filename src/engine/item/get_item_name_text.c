#include "slus.h"
#include "common.h"
#include "shared/item_ids.h"
#include "engine/item.h"

#include "sdk/libc.h"
#include "slus/data.h"

#include "shared/dungeon_item_entries.h"

/* Selects item text or a fallback, adjusts its special suffix, and passes it to submit_script_with_registered_context. */
void get_item_name_text(DungeonItemEntry *item, char *const *fallbacks) {
    const char *item_text;
    ItemCategory *category;
    ItemCategory *category_table;

    if ((item == 0) || (item->kind == ITEM_KIND_NONE)) {
        item_text = fallbacks[1];
    } else if (read_item_category_flag_ten(item) != 0) {
        item_text = fallbacks[0];
    } else {
        category_table = itemCategoryTable;
        category = &category_table[item->kind];
        if (category->record_format == 0) {
            item_text = category->records.full[item->subtype].text_08;
        } else {
            item_text = category->records.brief[item->subtype].text_08;
        }
        if ((item->kind == ITEM_KIND_FAMILIAR) && (is_lifted_familiar_item(item) != 0)) {
            strcpy(item_name_suffix_buffer, item_text);
            /* The three adjacent pointers start here. The last two form item_name_text_table. */
            strcpy(rindex(item_name_suffix_buffer, 0) - 0x12, item_name_suffix_texts[0]);
            item_text = item_name_suffix_buffer;
        }
    }
    submit_script_with_registered_context(item_text);
}
