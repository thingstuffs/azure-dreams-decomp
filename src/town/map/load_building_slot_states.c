#include "common.h"
#include "shared/game_state.h"
#include "town/map.h"
#include "town/menu/window.h"

typedef unsigned long uptr;

/* Copy the final two bytes of 34 records and clear the four destination flags. */
void load_building_slot_states(void)
{
    s32 entry_index;
    TownBuildingSlotRectangle *source_record;
    u8 *page;

    source_record = town_building_slot_rectangles;
    for (entry_index = 0; entry_index < 0x22; entry_index++) {
        GAME_STATE->building_slots[entry_index][0] = source_record[entry_index].first_building_id;
        GAME_STATE->building_slots[entry_index][1] = source_record[entry_index].second_building_id;
    }

    entry_index = 0;
    /* BYTES: Loading the named page changes the size of the palette clear loop. */
    page = (u8 *)0x80010000;
    do {
        u8 *flag_slot = (u8 *)((uptr)entry_index + (uptr)page);
        entry_index++;
        flag_slot[0x3608] = 0;
        flag_slot[0x360A] = 0;
    } while (entry_index < 2);
}
