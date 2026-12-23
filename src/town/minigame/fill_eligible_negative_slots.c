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

    for (slot_index = 0; slot_index < 2; slot_index++) {
        if (record->finishers[slot_index] < 0 && progress->lap_count >= 4) {
            record->finishers[slot_index] = new_value;
        }
    }
    if (record->finishers[0] == record->finishers[1]) {
        record->finishers[1] = -1;
    }
}
