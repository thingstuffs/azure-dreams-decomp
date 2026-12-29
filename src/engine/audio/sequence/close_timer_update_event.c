#include "common.h"
#include "engine/audio/sequence.h"
#include "sdk/libapi.h"
#include "slus/data.h"

/* audio_timer_setup_guard keeps timer 2 from being opened again while it is being closed. */
/* audio_timer_event_handle is the event handle returned by OpenEvent. */


/* Stops the periodic-update counter, disables and closes its event, and clears the update and setup guards. */
void close_timer_2_update_event(void)
{
    audio_timer_setup_guard = 1;
    EnterCriticalSection();
    StopRCnt(RCntCNT2);
    DisableEvent(audio_timer_event_handle);
    CloseEvent(audio_timer_event_handle);
    ExitCriticalSection();
    audio_update_guard = AUDIO_UPDATE_IDLE;
    audio_timer_setup_guard = 0;
}
