#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "engine/audio/sequence.h"
#include "shared/audio_commands.h"

/*
 * Routes a sound event by its high nibble. 0x1x assigns a sequence payload, 0x2x selects a marker table.
 * 0x7x stops, 0xEx pauses and 0xFx resumes: bit 0 stands for the sequence, bit 2 for the CD stream; bit 1 of
 * 0x7x stops the flagged voices. 0xBx to 0xDx fade out the sequence or the stream while it plays and is not
 * paused. Every other value goes to the mix actions.
 */
void dispatch_audio_event(s32 event) {
    s32 event_bits = event;
    s16 packed_event = event_bits;

    switch (event_bits & 0xF0) {
    case 0x10:
        assign_sound_payload_and_release_channel(packed_event);
        break;
    case 0x20:
        select_marker_table(packed_event);
        break;
    case 0x70:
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
    case 0xE0:
        if (event_bits & SOUND_KIND_SEQUENCE) {
            handle_sequence_control_code(AUDIO_PAUSE_SEQUENCE);
        }
        if (event_bits & SOUND_KIND_STREAM) {
            audio_handle_stream_control_event(AUDIO_PAUSE_STREAM);
        }
        break;
    case 0xF0:
        if (event_bits & SOUND_KIND_SEQUENCE) {
            handle_sequence_control_code(AUDIO_RESUME_SEQUENCE);
        }
        if (event_bits & SOUND_KIND_STREAM) {
            audio_handle_stream_control_event(AUDIO_RESUME_STREAM);
        }
        break;
    case 0xB0:
    case 0xC0:
    case 0xD0:
        if (packed_event & SOUND_KIND_SEQUENCE) {
            if (sound_playback_state.flags00 & SOUND_SEQUENCE_PLAYING) {
                if (!(sound_playback_state.flags00 & SOUND_SEQUENCE_PAUSED)) {
                    begin_sound_task_fade_out(packed_event & 0xFFF1, &sound_sequence_task);
                }
            }
        }
        if (packed_event & SOUND_KIND_STREAM) {
            if (sound_playback_state.flags00 & SOUND_STREAM_PLAYING) {
                if (!(sound_playback_state.flags00 & SOUND_STREAM_PAUSED)) {
                    begin_sound_task_fade_out(packed_event & 0xFFF4, &sound_stream_task);
                }
            }
        }
        break;
    default:
        dispatch_audio_mix_action(packed_event & 0xFF);
        break;
    }
}
