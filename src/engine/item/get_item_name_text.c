#include "slus.h"
#include "common.h"
#include "shared/item_ids.h"
#include "engine/item.h"

#include "sdk/libc.h"
#include "slus/data.h"

#include "shared/dungeon_item_entries.h"

/* Selects item text or a fallback, adjusts its special suffix, and passes it to submit_script_with_registered_context. */
void get_item_name_text(DungeonItemEntry *item, char *const *fallbacks) {
    char *item_text;
    s32 item_id;
    s32 record_words;
    ItemCategory *category;
    ItemCategory *category_table;
    s32 category_id;

    if ((item == 0) || (item->kind == ITEM_KIND_NONE)) {
        item_text = fallbacks[1];
    } else if (read_item_category_flag_ten(item) != 0) {
        item_text = fallbacks[0];
    } else {
                        /* category_table is set in a statement of its own before category_id is added, because the shorter form does not match. */
        category_table = itemCategoryTable;
        category_id = item->kind;
        category = category_table + category_id;
        if (category->record_format == 0) {
            item_id = item->subtype;
            record_words = item_id * 4;
        } else {
            item_id = item->subtype;
            record_words = item_id * 2;
        }
        record_words = record_words + item_id;
        record_words = record_words * 4;
        record_words = record_words + (s32)category->records;
        item_text = *(char **)(record_words + 8);
        record_words = item->kind;
        if ((record_words == ITEM_KIND_FAMILIAR) && (record_has_type_twenty(item) != 0)) {
            strcpy(item_name_suffix_buffer, item_text);
            /* The three adjacent pointers start here. The last two form item_name_text_table. */
            strcpy(rindex(item_name_suffix_buffer, 0) - 0x12, item_name_suffix_texts[0]);
            item_text = item_name_suffix_buffer;
        }
    }
    submit_script_with_registered_context(item_text);
}
