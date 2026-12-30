#include "common.h"

#include "engine/item.h"

/* Shuffle the non-null unidentified-name pointers among records that have one. */
void shuffle_category_item_data(s32 category) {
    ItemDataShuffle shuffle;
    s32 ptr_count;
    s32 index;
    s32 record_count;
    ItemRecord *records;
    ItemRecord *record;
    void *unidentified_name;

    ptr_count = 0;
    record_count = itemCategoryTable[category].count;
    records = itemCategoryTable[category].records.full;
    index = 0;
    if (record_count != 0) {
        record = records;
        do {
            unidentified_name = record->unidentified_name;
            if (unidentified_name != NULL) {
                shuffle.slots[ptr_count] = unidentified_name;
                ptr_count += 1;
            }
            index += 1;
            record += 1;
        } while (index < record_count);
    }

    index = 0;
    if (ptr_count > 0) {
        do {
            shuffle.indices[index] = index;
            index += 1;
        } while (index < ptr_count);
    }

    shuffle_byte_array(shuffle.indices, ptr_count);

    ptr_count = 0;
    index = 0;
    if (record_count != 0) {
        /* Indexed form keeps base+0xC (avoids IV strength-reduce to &field). */
        ItemDataShuffle *shuffle_buf = &shuffle;
        do {
            unidentified_name = records[index].unidentified_name;
            if (unidentified_name != NULL) {
                unidentified_name = shuffle_buf->slots[shuffle_buf->indices[ptr_count]];
                ptr_count += 1;
                records[index].unidentified_name = unidentified_name;
            }
            index += 1;
        } while (index < record_count);
    }
}
