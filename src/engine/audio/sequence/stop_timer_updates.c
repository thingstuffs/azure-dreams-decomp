#include "common.h"
#include "engine/audio/sequence.h"
#include "sdk/libapi.h"
#include "slus/data.h"

/* audio_timer_setup_guard is a flag used as a lock. */

/* Stops hardware timer 2 in a critical section, then clears the mode and lock flags. */
void stop_timer_2_updates(void)
{
    audio_timer_setup_guard = 1;
    EnterCriticalSection();
    StopRCnt(RCntCNT2);
    ExitCriticalSection();
    audio_update_guard = 0;
    audio_timer_setup_guard = 0;
}
