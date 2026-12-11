#include "common.h"
#include "shared/game_state.h"
#include "town/shop/item_pointer_removal_g00615.h"

#include "engine/town.h"

void itm_mon_koyaw_set(s32 slot, u8 *entry_flags, TownSlotSnapshot *record, s8 record_byte);

/* Processes type-0x13 entries whose associated record code is nonnegative. */
void clear_town_item_entries(void)
{
    if (GAME_STATE->item_list[0] != 0) {
        u32 data_base = 0x80010000;
        DungeonItemEntry **entry_slot = &GAME_STATE->item_list[0];

        do {
            u8 *entry = (u8 *)*entry_slot;

            if (entry[1] == 0x13) {
                s32 record_code = *(s8 *)(data_base + 0x333 +
                                          (entry[3] & 0x1F) * 84);

                if (record_code >= 0) {
                    itm_mon_koyaw_set(record_code & 0x3F, entry,
                                      &GAME_STATE->item_monsters[entry[3] & 0x1F], 0);
                    del_t_item_w_ptr(*entry_slot);
                    continue;
                }
            }
            entry_slot++;
        } while (*entry_slot != 0);
    }
}
