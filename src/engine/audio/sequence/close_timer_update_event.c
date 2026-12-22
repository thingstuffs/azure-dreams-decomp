#include "common.h"
#include "engine/audio/sequence.h"
#include "sdk/libapi.h"
#include "slus/data.h"

/* audio_timer_setup_guard guards the critical section. */
/* audio_timer_event_handle is the event handle returned by OpenEvent. */
/* audio_update_guard is the mode flag, also used by sound_tick_guarded_periodic_update and
 * sound_run_guarded_sequence_update. */


/* Stops the periodic-update counter, closes its event, and clears the mode and critical-section flags. */
void close_timer_2_update_event(void)
{
    audio_timer_setup_guard = 1;
    EnterCriticalSection();
    StopRCnt(0xF2000002);
    DisableEvent(audio_timer_event_handle);
    CloseEvent(audio_timer_event_handle);
    ExitCriticalSection();
    audio_update_guard = 0;
    audio_timer_setup_guard = 0;
}
