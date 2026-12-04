#include "shared/game_work.h"
#include "shared/minigame_body.h"
#include "town/minigame/entry_state.h"


/* Fill negative slots when eligibility is at least four, then clear a duplicate second slot. */
typedef unsigned char u8;
typedef short s16;
typedef int s32;

void fill_eligible_negative_slots(KeimaState *record, MinigameProgressPair16 *progress, s16 new_value)
{
    s32 slot_index;
    u8 *slot_cursor;
    slot_index = 0;
    slot_cursor = (u8 *)record;
    do {
        s16 *slot = (s16 *)(slot_cursor + ((u8 *)&record->finishers[0] - (u8 *)record));
        if (((*slot) < 0) && (progress->lap_count >= 4)) {
            *slot = new_value;
        }
        if (record) {
            slot_index += 1;
            slot_cursor += sizeof(s16);
        }
        else {
            slot_index += 1;
            slot_cursor += sizeof(s16);
        }
    }
    while (slot_index < 2);
    if (record->finishers[0] == record->finishers[1]) {
        record->finishers[1] = -1;
    }
}
