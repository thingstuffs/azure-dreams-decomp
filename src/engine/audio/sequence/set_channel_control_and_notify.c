#include "common.h"
#include "engine/audio/sequence.h"
#include "slus/utility_hooks.h"
#include "slus.h"
#include "engine/entity.h"

/* The shared audio channel control stores this seven-bit value at +0x1C. */



/* Set the program number of a sequence channel. */
void set_audio_channel_program(unsigned char entry_index, unsigned char program) {
    audio_channel_controls[entry_index].program = program;
}

/* Return without performing any work. */
void noop_midi_channel_pressure(s32 unused_arg0, s32 unused_arg1) {
}

/* Stores value masked to seven bits at index and calls the notifier with the low byte of value. */
void set_channel_control_and_notify(u8 index, s32 unused, s32 value) {
    audio_channel_controls[index].pitch_bend = value & 0x7F;
    noop_channel_control_notification(1, index, value & 0xFF);
}
