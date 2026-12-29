#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/audio/data.h"
#include "slus/data.h"
#include "slus/audio_sequence_state_data.h"





/* Advances the clock of each unfinished sequence track and handles the events whose delay has run out. Returns 0. */
s32 audio_tick_sequence_tracks(void)
{
    unsigned int track_index;
    SequenceTrack *track;
    s32 tick_total;
    s32 delay_ticks;
    s32 step_or_count;

    track_index = 0;
    if (audio_sequence_track_count == 0) {
        return 0;
    }
    do {
        track = &audio_sequence_tracks[track_index];
        if (track->track_finished == TRACK_ACTIVE) {
            step_or_count = (u16)track->tick_step;
            tick_total = track->tick_accumulator;
            tick_total += step_or_count;
            track->tick_accumulator = tick_total;
            if ((unsigned int)tick_total >= 0x100) {
                delay_ticks = track->delay_ticks;
                track->tick_accumulator = tick_total & 0xFF;
                if (delay_ticks == 0) {
                    do {
                        if (audio_sequence_format != SEQUENCE_FORMAT_KDT) {
                            dispatch_sequence_event(track);
                            if (track->track_finished != TRACK_ACTIVE) {
                                break;
                            }
                            track->delay_ticks = read_base_128_vlq(track);
                        } else if ((play_compact_sequence_event(track) & 0xFF) == KDT_READ_DELAY) {
                            if (track->track_finished != TRACK_ACTIVE) {
                                break;
                            }
                            track->delay_ticks = read_base_128_vlq(track);
                        } else if (track->track_finished != TRACK_ACTIVE) {
                            break;
                        }
                        if (track->delay_ticks != 0 && audio_sequence_active_division != 0) {
                            scale_value_with_remainder(track);
                        }
                    } while (track->delay_ticks == 0);
                    if (track->delay_ticks != 0) {
                        track->delay_ticks -= 1;
                    }
                } else {
                    track->delay_ticks = delay_ticks - 1;
                }
            }
        }
        step_or_count = audio_sequence_track_count;
        track_index++;
    } while (track_index < (unsigned int)step_or_count);
    return 0;
}
