#include "common.h"
#include "engine/audio/sequence.h"
#include "sdk/libapi.h"
#include "slus/data.h"

/* Stops hardware timer 2 in a critical section, then clears the update and setup guards. */
void stop_timer_2_updates(void)
{
    audio_timer_setup_guard = 1;
    EnterCriticalSection();
    StopRCnt(RCntCNT2);
    ExitCriticalSection();
    audio_update_guard = AUDIO_UPDATE_IDLE;
    audio_timer_setup_guard = 0;
}
