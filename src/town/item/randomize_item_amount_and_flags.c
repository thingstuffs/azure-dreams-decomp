#include "common.h"
#include "sdk/libc.h"

#include "shared/dungeon_item_entries.h"
#include "shared/item_ids.h"

/* The item kind selects the range of the signed amount and the high
 * flag bits. Kinds 15 through 17 can receive a negative adjustment.
 * The subtype and kind are preserved across the roll.
 *
 * Only the last two bytes are written, even in the default case,
 * which clears both fields. */
void randomize_item_amount_and_flags(DungeonItemEntry *item) {
    s16 amount;
    s32 flags;
    s32 roll;

    amount = flags = 0;
    switch (item->kind) {
    case ITEM_KIND_BALL:
        amount = (rand() & 7) | 4;
        break;
    case ITEM_KIND_SWORD:
    case ITEM_KIND_WAND:
    case ITEM_KIND_SHIELD:
        flags = -128;
        if ((rand() & 3) != 0) {
            break;
        }
        roll = (rand() & 3) - 1;
        amount = roll;
        if (roll >= 0) {
            break;
        }
        flags = -64;
        break;
    case ITEM_KIND_EGG:
        amount = rand() % 40 + 60;
        break;
    case ITEM_KIND_COIN:
        amount = 1;
        flags = COIN_VALUE_UNITS;
        break;
    }
    item->amount = amount;
    item->flags = flags;
}
