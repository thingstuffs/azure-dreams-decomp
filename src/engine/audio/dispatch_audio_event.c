#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "engine/audio/sequence.h"
#include "shared/audio_commands.h"

/* These masks keep one destination in the packed_event passed to begin_sound_task_fade_out. */
enum AudioFadeEventMask {
    AUDIO_FADE_SEQUENCE_MASK = 0xFFF1, /* Keep the fade speed and sequence bit for the music task */
    AUDIO_FADE_STREAM_MASK = 0xFFF4, /* Keep the fade speed and stream bit for the CD task */
};

/* The group field in event_bits routes the event to a sound handler. */
#define AUDIO_EVENT_GROUP_MASK 0xF0 /* Select the high nibble of a driver event, leaving out its target bits */

/* Routes a sound event by its high nibble. 0x1x assigns a bank payload, 0x2x selects a marker table. 0x7x stops, 0xEx
 * pauses and 0xFx resumes: bit 0 stands for the sequence, bit 2 for the CD stream; bit 1 of 0x7x stops the effect
 * voices. 0xBx to 0xDx fade out the sequence or the stream while it plays and is not paused. Every other value goes to
 * the mix actions.
 */
void dispatch_audio_event(s32 event) {
    s32 event_bits = event;
    s16 packed_event = event_bits;

    switch (event_bits & AUDIO_EVENT_GROUP_MASK) {
    case AUDIO_LOAD_BANK_GROUP:
        assign_sound_payload_and_release_channel(packed_event);
        break;
    case AUDIO_MARKERS_GROUP:
        select_marker_table(packed_event);
        break;
    case AUDIO_STOP_GROUP:
        if (event_bits & SOUND_KIND_SEQUENCE) {
            handle_sequence_control_code(AUDIO_STOP_SEQUENCE);
        }
        if (event_bits & SOUND_KIND_EFFECTS) {
            stop_effect_voices_of_loaded_banks();
        }
        if (event_bits & SOUND_KIND_STREAM) {
            audio_handle_stream_control_event(AUDIO_STOP_CD);
        }
        break;
    case AUDIO_PAUSE_GROUP:
        if (event_bits & SOUND_KIND_SEQUENCE) {
            handle_sequence_control_code(AUDIO_PAUSE_SEQUENCE);
        }
        if (event_bits & SOUND_KIND_STREAM) {
            audio_handle_stream_control_event(AUDIO_PAUSE_STREAM);
        }
        break;
    case AUDIO_RESUME_GROUP:
        if (event_bits & SOUND_KIND_SEQUENCE) {
            handle_sequence_control_code(AUDIO_RESUME_SEQUENCE);
        }
        if (event_bits & SOUND_KIND_STREAM) {
            audio_handle_stream_control_event(AUDIO_RESUME_STREAM);
        }
        break;
    case AUDIO_FADE_FAST_GROUP:
    case AUDIO_FADE_GROUP:
    case AUDIO_FADE_SLOW_GROUP:
        if (packed_event & SOUND_KIND_SEQUENCE) {
            if (sound_playback_state.playback_flags & SOUND_SEQUENCE_PLAYING) {
                if (!(sound_playback_state.playback_flags & SOUND_SEQUENCE_PAUSED)) {
                    begin_sound_task_fade_out(packed_event & AUDIO_FADE_SEQUENCE_MASK, &sound_sequence_task);
                }
            }
        }
        if (packed_event & SOUND_KIND_STREAM) {
            if (sound_playback_state.playback_flags & SOUND_STREAM_PLAYING) {
                if (!(sound_playback_state.playback_flags & SOUND_STREAM_PAUSED)) {
                    begin_sound_task_fade_out(packed_event & AUDIO_FADE_STREAM_MASK, &sound_stream_task);
                }
            }
        }
        break;
    default:
        dispatch_audio_mix_action(packed_event & 0xFF);
        break;
    }
}
