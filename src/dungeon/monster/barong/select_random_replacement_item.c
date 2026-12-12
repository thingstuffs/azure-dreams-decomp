#include "common.h"
#include "dungeon/system/random_range.h"
#include "shared/entity.h"
#include "dungeon/monster/barong.h"

/* Select a random eligible dungeon item and initialize its parameters. */
s32 select_random_replacement_item(BarongItemDescriptor *selection, u8 *context)
{
    ItemCategory *item_category_table;
    ItemCategory *candidate_category;
    s32 retries_left;
    s32 accepted;
    s32 category_index;
    s32 item_index;
    s32 original_class;
    s32 class_check;
    s32 item_param;

    accepted = 0;
    retries_left = 15;
    {
        ItemRecord *records = item_category_groups[selection->group].records;
        original_class = records[selection->index].flags & 0x3000;
    }
    item_category_table = item_category_groups;

    for (; retries_left >= 0; retries_left--) {
        category_index = random_dungeon_range_16(1, 19);
        candidate_category = (ItemCategory *)((u32)((u8)category_index * sizeof(ItemCategory))
            + (unsigned long)item_category_table);

        if (candidate_category->count == 1 || (u8)category_index == 18 || (u8)category_index == 14) {
            continue;
        }

        item_index = random_dungeon_range_16(1, (u16)(candidate_category->count - 1));
        {
            ItemRecord *records = candidate_category->records;
            if (records[(u8)item_index].flags & 0x10) {
                continue;
            }
        }

        /*
         * BUG: selection still names the original item, so the rarity checks compare it with itself. Check the
         * candidate's rarity instead.
         * Found and documented by the Azure Dreams community
         * (adrando.com/guide/bugs.html).
         */
        if (retries_left >= 12) {
            ItemRecord *records = item_category_table[selection->group].records;
            class_check = records[selection->index].flags & 0x3000;
            if (original_class == class_check) {
                accepted = 1;
            }
            class_check = accepted;
        } else {
            ItemRecord *records = item_category_table[selection->group].records;
            class_check = records[selection->index].flags & 0x3000;
            if (original_class >= class_check) {
                accepted = 1;
            }
            class_check = accepted;
        }

        if (class_check != 0) {
            selection->group = category_index;
            selection->index = item_index;
            selection->param = 0;
            selection->flags = 0;
            if ((u8)category_index == 4) {
                selection->flags = 0x80;
                if ((u8)item_index == 17) {
                    item_param = 1;
                } else {
                    item_param = (context[0x25] + 15) / 16;
                }
                selection->param = item_param;
            }
            return 1;
        }
    }

    return 0;
}
