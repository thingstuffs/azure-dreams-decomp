#include "common.h"
#include "town/shop.h"
#include "shared/game_state.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_ids.h"


/* itm_mon_koyaw_set: Stores the item in the given town slot; for a familiar, also copies its monster record there and
 * points the item at it. */
void itm_mon_koyaw_set(s32 slot, DungeonItemEntry *entry, TownSlotSnapshot *snapshot, s8 taken_from_hut)
{
    u8 *entry_base;
    u8 *copy_flags;
    u8 *copy_page;
    u8 *record_base;
    s32 flag_bits;
    s32 flags_offset;

    entry_base = (u8 *)0x80010000;
    entry_base += slot * 4;
    entry_base[0x980] = entry->subtype;
    entry_base[0x981] = entry->kind;
    entry_base[0x982] = entry->amount;
    entry_base[0x983] = entry->flags;

    if (entry->kind == ITEM_KIND_FAMILIAR) {
        GAME_STATE->town_monsters[slot] = *snapshot;
        flags_offset = slot * 4;
        copy_page = (u8 *)0x80010000;
        copy_flags = copy_page + flags_offset;
        record_base = copy_page + (slot * 0x54);
        flag_bits = copy_flags[0x983];
        flag_bits &= 0xC0;
        flag_bits |= slot;
        copy_flags[0x983] = flag_bits;
        record_base[0xAC4] = taken_from_hut;
    }
}

/* The base address is set up again as copy_page after the record copy, to match the original. */
