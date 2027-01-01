/* Submit an item description, using a fallback for an empty slot or an unknown name. */
#include "slus.h"
#include "common.h"
#include "shared/item_ids.h"
#include "engine/item.h"

#include "sdk/libc.h"
#include "slus/data.h"

#include "shared/dungeon_item_entries.h"

/* Selects item text or a fallback, adjusts its special suffix, and passes it to submit_script_with_registered_context. */
void submit_item_description_or_fallback(DungeonItemEntry *item, char *const *fallbacks) {
    const char *item_text;
    ItemCategory *category;
    ItemCategory *category_table;

    if ((item == NULL) || (item->kind == ITEM_KIND_NONE)) {
        item_text = fallbacks[1];
    } else if (read_item_category_flag_ten(item) != 0) {
        item_text = fallbacks[0];
    } else {
        category_table = itemCategoryTable;
        category = &category_table[item->kind];
        if (category->record_format == 0) {
            item_text = category->records.full[item->subtype].description;
        } else {
            item_text = category->records.brief[item->subtype].description;
        }
        if ((item->kind == ITEM_KIND_FAMILIAR) && (is_lifted_familiar_item(item) != 0)) {
            strcpy(item_description_buffer, item_text);
            /* For a lifted familiar, copy the description and replace its final 18 bytes with the special suffix. */
            strcpy(rindex(item_description_buffer, 0) - 0x12, item_name_suffix_texts[0]);
            item_text = item_description_buffer;
        }
    }
    submit_script_with_registered_context(item_text);
}

/* Submit the item description using the default fallback texts. */
void submit_item_description(struct DungeonItemEntry *item) {
    submit_item_description_or_fallback(item, item_description_fallback_texts);
}

/* Return ITEM_NAME_UNKNOWN if the name of the item is not known yet, else 0. */
int read_item_category_flag_ten(struct DungeonItemEntry *item) {
    return get_dungeon_item_identification_flags(item) & ITEM_NAME_UNKNOWN;
}
