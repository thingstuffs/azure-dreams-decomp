#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/system/random_range.h"
#include "shared/entity.h"
#include "dungeon/monster/barong.h"

/* Select a random eligible dungeon item and initialize its parameters. */
s32 select_random_replacement_item(DungeonItemEntry *selection, ActorRecord *actor)
{
    ItemCategory *candidate_category;
    s32 retries_left;
    s32 accepted;
    u8 category_index;
    u8 item_index;
    s32 original_class;
    s32 class_check;
    s32 item_param;

    accepted = 0;
    retries_left = 15;
    original_class = item_category_groups[selection->kind].records.full[selection->subtype].flags & ITEM_RARITY_MASK;

    for (; retries_left >= 0; retries_left--) {
        category_index = random_dungeon_range_16(1, 19);
        candidate_category = &item_category_groups[category_index];

        if (candidate_category->count == 1 || category_index == 18 || category_index == 14) {
            continue;
        }

        item_index = random_dungeon_range_16(1, (u16)(candidate_category->count - 1));
        if (candidate_category->records.full[item_index].flags & ITEM_NEVER_RANDOM) {
            continue;
        }

        /*
         * BUG: selection still names the original item, so the rarity checks compare it with itself. Check the
         * candidate's rarity instead.
         * Found and documented by the Azure Dreams community
         * (adrando.com/guide/bugs.html).
         */
        if (retries_left >= 12) {
            ItemRecord *records = item_category_groups[selection->kind].records.full;
            class_check = records[selection->subtype].flags & ITEM_RARITY_MASK;
            if (original_class == class_check) {
                accepted = 1;
            }
            class_check = accepted;
        } else {
            ItemRecord *records = item_category_groups[selection->kind].records.full;
            class_check = records[selection->subtype].flags & ITEM_RARITY_MASK;
            if (original_class >= class_check) {
                accepted = 1;
            }
            class_check = accepted;
        }

        if (class_check != 0) {
            selection->kind = category_index;
            selection->subtype = item_index;
            selection->amount = 0;
            selection->flags = 0;
            if (category_index == 4) {
                selection->flags = ITEM_UNIDENTIFIED;
                if (item_index == 17) {
                    item_param = 1;
                } else {
                    item_param = (actor->creature.mp + 15) / 16;
                }
                selection->amount = item_param;
            }
            return 1;
        }
    }

    return 0;
}
