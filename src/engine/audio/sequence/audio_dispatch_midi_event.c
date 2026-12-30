#include "common.h"
#include "engine/entity.h"
#include "engine/audio/sequence.h"
#include "slus.h"
#include "slus/audio_sequence_state_data.h"

/* Dispatch a MIDI channel event and handle track state save, restore, and repeat controls. */
void audio_dispatch_midi_event(SequenceTrack *track, s32 status, s32 first_data, s32 second_data) {
    s32 channel;
    u32 track_index;
    s32 track_count;
    u8 event_data;
    channel = status & MIDI_CHANNEL_MASK;
    event_data = first_data;
    switch (status & MIDI_STATUS_GROUP_MASK) {
    case MIDI_NOTE_OFF:
        audio_sequence_note_off(channel, event_data, second_data & 0xFF);
        return;

    case MIDI_NOTE_ON: {
        u8 velocity = second_data;
        if (velocity != 0) {
            start_channel_note(channel, event_data, velocity);
        } else {
            audio_sequence_note_off(channel, event_data, 0);
        }
        return;
    }

    case MIDI_KEY_PRESSURE:
        noop_midi_aftertouch(channel, event_data, second_data & 0xFF);
        return;

    case MIDI_CONTROL_CHANGE:
        if (event_data == MIDI_CONTROL_NRPN_HIGH) {
            if ((second_data & 0xFF) == SEQUENCE_LOOP_START) {
                if (audio_sequence_multitrack_mode != SEQUENCE_SINGLE_TRACK) {
                    for (track_index = 0; track_index < audio_sequence_track_count; track_index++) {
                        audio_sequence_tracks[track_index].loop_position = audio_sequence_tracks[track_index].position;
                        audio_sequence_tracks[track_index].loop_count = 0x14;
                        audio_sequence_tracks[track_index].loop_delay_ticks =
                            audio_sequence_tracks[track_index].delay_ticks;
                        audio_sequence_tracks[track_index].loop_delay_remainder =
                            audio_sequence_tracks[track_index].delay_remainder;
                        audio_sequence_tracks[track_index].loop_track_finished =
                            audio_sequence_tracks[track_index].track_finished;
                        audio_sequence_tracks[track_index].loop_running_status =
                            audio_sequence_tracks[track_index].running_status;
                    }
                } else {
                    track->loop_count = SEQUENCE_LOOP_FOREVER;
                    track->loop_position = track->position;
                }
            } else if ((second_data & 0xFF) == SEQUENCE_LOOP_END) {
                if (track->loop_count != 0) {
                    if (track->loop_count < SEQUENCE_LOOP_FOREVER) {
                        track->loop_count--;
                    }
                    if (audio_sequence_multitrack_mode != SEQUENCE_SINGLE_TRACK) {
                        for (track_index = 0; track_index < audio_sequence_track_count; track_index++) {
                            audio_sequence_tracks[track_index].position =
                                audio_sequence_tracks[track_index].loop_position;
                            audio_sequence_tracks[track_index].delay_ticks =
                                audio_sequence_tracks[track_index].loop_delay_ticks;
                            audio_sequence_tracks[track_index].delay_remainder =
                                audio_sequence_tracks[track_index].loop_delay_remainder;
                            audio_sequence_tracks[track_index].track_finished =
                                audio_sequence_tracks[track_index].loop_track_finished;
                            audio_sequence_tracks[track_index].running_status =
                                audio_sequence_tracks[track_index].loop_running_status;
                        }
                    } else {
                        track->position = track->loop_position;
                    }
                }
            }
        }
        if (event_data == MIDI_CONTROL_DATA) {
            if (audio_channel_controls[channel & 0xFF].nrpn_high == SEQUENCE_LOOP_START) {
                if (audio_sequence_multitrack_mode != SEQUENCE_SINGLE_TRACK) {
                    if (audio_sequence_track_count != 0) {
                        s32 repeat_count;
                        track_index = 0;
                        repeat_count = second_data & 0xFF;
                        track_count = audio_sequence_track_count;
                        do {
                            audio_sequence_tracks[track_index].loop_count = repeat_count;
                            track_index++;
                        } while (track_index < (u32)track_count);
                    }
                } else {
                    track->loop_count = second_data & 0xFF;
                    return;
                }
            }
        }
        audio_apply_channel_control(channel, event_data, second_data & 0xFF);
        return;

    case MIDI_PITCH_BEND:
        set_channel_control_and_notify(channel, event_data, second_data & 0xFF);
        return;

    case MIDI_PROGRAM_CHANGE:
        set_audio_channel_program(channel, event_data);
        return;

    case MIDI_CHANNEL_PRESSURE:
        noop_midi_channel_pressure(channel, event_data);
        return;
    }
}
