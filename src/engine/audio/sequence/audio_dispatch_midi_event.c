#include "common.h"
#include "engine/entity.h"
#include "engine/audio/sequence.h"
#include "slus.h"
#include "slus/audio_sequence_state_data.h"

typedef struct
{
    u8 pad00[0x4D];
    u8 unk4D;
    u8 pad4E[0x9C - 0x4E];
}
S_80084960;
extern S_80084960 audio_channel_controls[];
/* Dispatch a MIDI channel event and handle track state save, restore, and repeat controls. */
void audio_dispatch_midi_event(SequenceTrack *track_arg, s32 status, s32 first_data, s32 second_data)
{
    s32 channel;
    u32 track_index;
    s32 track_count;
    u8 event_data;
    channel = status & 0xF;
    event_data = first_data;
    switch (status & 0xF0) {
    case 0x80:
        audio_sequence_note_off(channel, event_data & 0xFF, second_data & 0xFF);
        return;

    case 0x90: {
        u8 velocity = second_data;
        if (velocity != 0) {
            start_channel_note(channel, event_data & 0xFF, velocity);
        } else {
            audio_sequence_note_off(channel, event_data & 0xFF, 0);
        }
        return;
    }

    case 0xA0:
        noop_midi_aftertouch(channel, event_data & 0xFF, second_data & 0xFF);
        return;

    case 0xB0:
        if ((event_data & 0xFF) == 0x63) {
            if ((second_data & 0xFF) == 0x14) {
                if (audio_sequence_multitrack_mode[0] != 0) {
                    for (track_index = 0; track_index < *(u32 *)&audio_sequence_track_count; track_index++) {
                        audio_sequence_tracks[track_index].loop_position = audio_sequence_tracks[track_index].position;
                        audio_sequence_tracks[track_index].loop_count = 0x14;
                        audio_sequence_tracks[track_index].unk_14 = audio_sequence_tracks[track_index].delay_ticks;
                        audio_sequence_tracks[track_index].unk_44 = audio_sequence_tracks[track_index].delay_remainder;
                        audio_sequence_tracks[track_index].unk_30 = audio_sequence_tracks[track_index].track_finished;
                        audio_sequence_tracks[track_index].unk_4B = audio_sequence_tracks[track_index].running_status;
                    }
                }
                else {
                    track_arg->loop_count = 0x7F;
                    track_arg->loop_position = track_arg->position;
                }
            }
            else if ((second_data & 0xFF) == 0x1E) {
                if (track_arg->loop_count != 0) {
                    if (track_arg->loop_count < 0x7FU) {
                        track_arg->loop_count = track_arg->loop_count - 1;
                    }
                    if (audio_sequence_multitrack_mode[0] != 0) {
                        for (track_index = 0; track_index < *(u32 *)&audio_sequence_track_count; track_index++) {
                            audio_sequence_tracks[track_index].position = audio_sequence_tracks[track_index].loop_position;
                            audio_sequence_tracks[track_index].delay_ticks = audio_sequence_tracks[track_index].unk_14;
                            audio_sequence_tracks[track_index].delay_remainder = audio_sequence_tracks[track_index].unk_44;
                            audio_sequence_tracks[track_index].track_finished = audio_sequence_tracks[track_index].unk_30;
                            audio_sequence_tracks[track_index].running_status = audio_sequence_tracks[track_index].unk_4B;
                        }
                    }
                    else {
                        track_arg->position = track_arg->loop_position;
                    }
                }
            }
        }
        if ((event_data & 0xFF) == 6) {
            if (audio_channel_controls[channel & 0xFF].unk4D == 0x14) {
                if (audio_sequence_multitrack_mode[0] != 0) {
                    if (audio_sequence_track_count[0] != 0) {
                        s32 repeat_count;
                        track_index = 0;
                        repeat_count = second_data & 0xFF;
                        track_count = audio_sequence_track_count[0];
                        do {
                            audio_sequence_tracks[track_index].loop_count = repeat_count;
                            track_index++;
                        }
                        while (track_index < ((u32) track_count));
                    }
                }
                else {
                    track_arg->loop_count = second_data & 0xFF;
                    return;
                }
            }
        }
        audio_apply_channel_control(channel, event_data & 0xFF, second_data & 0xFF);
        return;

    case 0xE0:
        set_channel_control_and_notify(channel, event_data & 0xFF, second_data & 0xFF);
        return;

    case 0xC0:
        set_audio_channel_program(channel, event_data & 0xFF);
        return;

    case 0xD0:
        noop_midi_channel_pressure(channel, event_data & 0xFF);
        return;
    }
}
