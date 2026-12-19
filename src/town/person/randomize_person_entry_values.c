#include "common.h"
#include "sdk/libc.h"

#include "shared/dungeon_item_entries.h"

/* The item kind selects the range of the signed amount and the high
 * flag bits. Kinds 15 through 17 can receive a negative adjustment.
 * The subtype and kind are preserved across the roll.
 *
 * Only the last two bytes are written, even in the default case,
 * which clears both fields. */
void randomize_person_entry_values(DungeonItemEntry *record) {
    s16 amount;
    s32 flags;
    register DungeonItemEntry *entry = record;
    s32 roll;

    amount = flags = 0;
    switch (entry->kind) {
    case 4:
        amount = (rand() & 7) | 4;
        break;
    case 15:
    case 16:
    case 17:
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
    case 18:
        amount = rand() % 40 + 60;
        break;
    case 14:
        amount = 1;
        flags = 0;
        break;
    }
    entry->amount = amount;
    entry->flags = flags;
}
