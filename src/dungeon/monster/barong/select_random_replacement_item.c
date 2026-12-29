#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/system/random_range.h"
#include "shared/entity.h"
#include "dungeon/monster/barong.h"
#include "shared/item_ids.h"

/* Select a random eligible dungeon item and initialize its parameters. */
s32 select_random_replacement_item(DungeonItemEntry *selection, ActorRecord *actor)
{
    ItemCategory *candidate_category;
    s32 retries_left;
    s32 accepted;
    u8 category_index;
    u8 item_index;
    s32 original_rarity;
    s32 rarity;
    s32 is_accepted;
    s32 amount;

    accepted = 0;
    retries_left = 15;
    original_rarity = item_category_groups[selection->kind].records.full[selection->subtype].flags & ITEM_RARITY_MASK;

    for (; retries_left >= 0; retries_left--) {
        category_index = random_dungeon_range_16(ITEM_KIND_HERB, ITEM_KIND_FAMILIAR);
        candidate_category = &item_category_groups[category_index];

        if (candidate_category->count == 1 || category_index == ITEM_KIND_EGG || category_index == ITEM_KIND_COIN) {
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
            rarity = records[selection->subtype].flags & ITEM_RARITY_MASK;
            if (original_rarity == rarity) {
                accepted = 1;
            }
            is_accepted = accepted;
        } else {
            ItemRecord *records = item_category_groups[selection->kind].records.full;
            rarity = records[selection->subtype].flags & ITEM_RARITY_MASK;
            if (original_rarity >= rarity) {
                accepted = 1;
            }
            is_accepted = accepted;
        }

        if (is_accepted != 0) {
            selection->kind = category_index;
            selection->subtype = item_index;
            selection->amount = 0;
            selection->flags = 0;
            if (category_index == ITEM_KIND_BALL) {
                selection->flags = ITEM_UNIDENTIFIED;
                if (item_index == ITEM_ACID_RAIN_BALL) {
                    amount = 1;
                } else {
                    amount = (actor->creature.mp + 15) / 16;
                }
                selection->amount = amount;
            }
            return 1;
        }
    }

    return 0;
}
