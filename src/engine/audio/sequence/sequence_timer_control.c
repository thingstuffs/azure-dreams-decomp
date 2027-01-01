/* Timer 2 setup and control of sequence updates. */
#include "common.h"
#include "engine/audio.h"
#include "engine/audio/sequence.h"
#include "slus/data.h"
#include "slus.h"

/* Updates timer 2 for audio slot service states 1 through 3, then enables audio timer updates. */
void enable_audio_timer_updates(void) {
    if (audio_timer_service_state[0] > 0) {
        if (audio_timer_service_state[0] < 4) {
            open_timer_2_update_event();
        }
    }
    audio_timer_update_enabled.sequence_and_voice_updates_enabled = 1;
}

/* Invokes enable_audio_timer_updates with no arguments. */
void service_audio_timer_callback(void) {
    enable_audio_timer_updates();
}

/* Set the audio timer service state. Values 1 through 3 select timer 2. */
void set_audio_timer_state(int value) {
    audio_timer_service_state[0] = value;
}

/* Run the guarded sequence update when audio timer updates are enabled. */
void run_enabled_sound_sequence_update(void) {
    if (audio_timer_update_enabled.sequence_and_voice_updates_enabled) {
        sound_run_guarded_sequence_update();
    }
}
