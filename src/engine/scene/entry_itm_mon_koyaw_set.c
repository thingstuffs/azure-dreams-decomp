#include "common.h"
#include "shared/game_state.h"

#include "engine/scene.h"
#include "shared/dungeon_item_entries.h"

void itm_mon_koyaw_set(s32 slot, u8 *entry_flags, TownSlotSnapshot *record, s8 record_byte);

/* Process kind 0x13 entries with nonnegative codes in their indexed records. */
void refresh_monster_items_from_creature_records(void) {
    s32 repeat;
    DungeonItemEntry **cursor;
    DungeonItemEntry *entry;
    s32 record_offset;
    u32 data_page;
    s32 record_code;

    if (GAME_STATE->item_list[0] != 0) {
        data_page = 0x80010000;
        cursor = GAME_STATE->item_list;
        do {
            entry = *cursor;
            if (entry->kind == 0x13) {
                record_offset = (entry->flags & 0x1F) * 0x54;
                record_code = *(s8 *)(record_offset + data_page + 0x333);
                if (record_code >= 0) {
                    itm_mon_koyaw_set(record_code & 0x3F, (u8 *)entry,
                                      &GAME_STATE->item_monsters[entry->flags & 0x1F], 1);
                }
            }
            cursor++;

            repeat = (*cursor != 0);
        } while (repeat);
    }
}
