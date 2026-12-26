#include "common.h"
#include "engine/audio/sequence.h"
#include "slus/data.h"
#include "sdk/libapi.h"

/* audio_timer_setup_guard is the "in progress" flag for the root counter and event setup. */
/* audio_timer_event_handle: stores the event handle returned by OpenEvent. */
/* audio_update_guard: mode/status flag, cleared at the end of the init sequence. */

/* Set up the root counter interrupt event and start the counter unless setup is in progress. */
void open_timer_2_update_event(void)
{
    if (audio_timer_setup_guard == 0) {
        audio_timer_setup_guard = 1;
        EnterCriticalSection();
        audio_timer_event_handle = OpenEvent(RCntCNT2, EvSpINT, EvMdINTR, sound_tick_guarded_periodic_update);
        EnableEvent(audio_timer_event_handle);
        SetRCnt(RCntCNT2, 0x1C00, 0x1000);
        StartRCnt(RCntCNT2);
        ExitCriticalSection();
        audio_update_guard = 0;
        audio_timer_setup_guard = 0;
    }
}
