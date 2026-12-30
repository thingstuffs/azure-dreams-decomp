#include "common.h"
#include "shared/game_work.h"
#include "shared/minigame_body.h"
#include "town/minigame/entry_state.h"

/* Records the first two different lanes that have four laps of the Keima race. */
void record_race_track_finisher_after_four_laps(KeimaState *course, MinigameProgressPair16 *progress, s16 lane) {
    s32 slot_index;

    for (slot_index = 0; slot_index < 2; slot_index++) {
        if (course->finishers[slot_index] < 0 && progress->lap_count >= KEIMA_LAPS) {
            course->finishers[slot_index] = lane;
        }
    }
    if (course->finishers[0] == course->finishers[1]) {
        course->finishers[1] = -1;
    }
}
