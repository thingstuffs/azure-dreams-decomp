/* MIDI channel events select a program, ignore channel pressure or set pitch bend. */
#include "common.h"
#include "engine/audio/sequence.h"
#include "slus/utility_hooks.h"
#include "slus.h"
#include "engine/entity.h"

/* Select the channel's program for subsequent tone lookups. */
void set_audio_channel_program(unsigned char entry_index, unsigned char program) {
    audio_channel_controls[entry_index].program = program;
}

/* Return without performing any work. */
void noop_midi_channel_pressure(s32 unused_arg0, s32 unused_arg1) {
}

/* Stores pitch_bend masked to seven bits at index and calls the notifier with the low byte of value. */
void set_channel_pitch_bend_and_notify(u8 index, s32 unused, s32 pitch_bend) {
    audio_channel_controls[index].pitch_bend = pitch_bend & MIDI_DATA_MASK;
    noop_channel_control_notification(1, index, pitch_bend & 0xFF);
}
