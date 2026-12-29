#ifndef ENGINE_AUDIO_MIDI_H
#define ENGINE_AUDIO_MIDI_H

/* The bytes of a music sequence. The three formats differ in their headers; the first two hold ordinary MIDI
 * events, the third a shorter form of them. */

/* First word of a sequence */
#define SEQUENCE_MAGIC_SEQ 0x53455170  /* "pQES" */
#define SEQUENCE_MAGIC_MIDI 0x6468544D /* "MThd" */
#define SEQUENCE_MAGIC_KDT 0x2054444B  /* "KDT " */

/* audio_sequence_format */
enum SequenceFormat {
    SEQUENCE_FORMAT_SEQ = 0,
    SEQUENCE_FORMAT_MIDI = 1,
    SEQUENCE_FORMAT_KDT = 2
};

/* Status byte of an event, without its channel */
enum MidiStatus {
    MIDI_NOTE_OFF = 0x80,
    MIDI_NOTE_ON = 0x90,
    MIDI_KEY_PRESSURE = 0xA0,
    MIDI_CONTROL_CHANGE = 0xB0,
    MIDI_PROGRAM_CHANGE = 0xC0,
    MIDI_CHANNEL_PRESSURE = 0xD0,
    MIDI_PITCH_BEND = 0xE0,
    MIDI_SYSTEM_EXCLUSIVE = 0xF0,
    MIDI_SYSTEM_EXCLUSIVE_END = 0xF7,
    MIDI_META = 0xFF
};

/* Type of a meta event */
enum MidiMeta {
    MIDI_META_END_OF_TRACK = 0x2F,
    MIDI_META_TEMPO = 0x51, /* microseconds in a quarter note */
    MIDI_META_SMPTE_OFFSET = 0x54,
    MIDI_META_TIME_SIGNATURE = 0x58,
    MIDI_META_KEY_SIGNATURE = 0x59
};

/* Controller number of a control change. The standard numbers have their MIDI names; 2, 3, 4, 12, 20 to 23 and
 * 25 to 28 and 30 have a meaning of their own here. The vibrato of 1 to 3 belongs to the channel, that of 20 to
 * 23 starts again with each note. */
enum MidiControl {
    MIDI_CONTROL_MODULATION = 1, /* the depth of the vibrato, or its time, by MIDI_CONTROL_VIBRATO_MODE */
    MIDI_CONTROL_VIBRATO_TIME = 2, /* or its depth, by MIDI_CONTROL_VIBRATO_MODE */
    MIDI_CONTROL_VIBRATO_MODE = 3, /* from 64 on, the two before change places */
    MIDI_CONTROL_START_AT_PLAIN_PITCH = 4, /* from 64 on, a new note starts at the plain pitch of its start note, and the channel's pitch bend is set to the centre */
    MIDI_CONTROL_PORTAMENTO_TIME = 5,
    MIDI_CONTROL_DATA = 6, /* value for the parameter that NRPN_LOW and NRPN_HIGH chose */
    MIDI_CONTROL_VOLUME = 7,
    MIDI_CONTROL_PAN = 10,
    MIDI_CONTROL_EXPRESSION = 11,
    MIDI_CONTROL_VOLUME_SQUARING = 12,
    MIDI_CONTROL_NOTE_VIBRATO_DELAY = 20,
    MIDI_CONTROL_NOTE_VIBRATO_RATE = 21,
    MIDI_CONTROL_NOTE_VIBRATO_DEPTH = 22,
    MIDI_CONTROL_NOTE_VIBRATO_RAMP = 23,
    MIDI_CONTROL_NOTE_TREMOLO_DELAY = 25,
    MIDI_CONTROL_NOTE_TREMOLO_RATE = 26,
    MIDI_CONTROL_NOTE_TREMOLO_DEPTH = 27,
    MIDI_CONTROL_NOTE_TREMOLO_RAMP = 28,
    MIDI_CONTROL_MASTER_LEVEL = 30,
    MIDI_CONTROL_SUSTAIN = 64,
    MIDI_CONTROL_REVERB = 91, /* a switch: 0 as the tone says, 1 off, 2 and more on */
    MIDI_CONTROL_NRPN_LOW = 98,  /* enum ToneOperation */
    MIDI_CONTROL_NRPN_HIGH = 99, /* tone number, or a loop mark */
    /* the next three all end the whole sequence and reset its channels */
    MIDI_CONTROL_ALL_SOUND_OFF = 120,
    MIDI_CONTROL_RESET = 121,
    MIDI_CONTROL_ALL_NOTES_OFF = 123,
    MIDI_CONTROL_MONO = 126 /* 0 is off */
};

/* Values of MIDI_CONTROL_NRPN_HIGH that mark a loop; MIDI_CONTROL_DATA then holds the number of repeats, one
 * less than that of the rounds. */
#define SEQUENCE_LOOP_START 20
#define SEQUENCE_LOOP_END 30
#define SEQUENCE_LOOP_FOREVER 0x7FU /* SequenceTrack.loop_count: loops without end */

/* AudioChannelControl.tone_operation: what MIDI_CONTROL_DATA changes in a tone of the bank or in the reverb. */
enum ToneOperation {
    TONE_SET_MODE = 1,
    TONE_SET_LOWEST_NOTE = 2,
    TONE_SET_HIGHEST_NOTE = 3,
    TONE_SET_ATTACK_LINEAR = 4,
    TONE_SET_ATTACK_EXPONENTIAL = 5,
    TONE_SET_DECAY = 6,
    TONE_SET_SUSTAIN_LEVEL = 7,
    TONE_SET_SUSTAIN_LINEAR = 8,
    TONE_SET_SUSTAIN_EXPONENTIAL = 9,
    TONE_SET_RELEASE_LINEAR = 10,
    TONE_SET_RELEASE_EXPONENTIAL = 11,
    TONE_SET_SUSTAIN_DIRECTION = 12, /* up to 64 the sustain falls, above it rises */
    TONE_SET_REVERB_TYPE = 15,
    TONE_SET_REVERB_DEPTH = 16,
    TONE_SET_ECHO_FEEDBACK = 17,
    TONE_SET_ECHO_DELAY = 18,
    TONE_SET_DELAY_DELAY = 19
};

/* Commands of the KDT format: a byte with bit 7 set holds one of these or a controller number. Bit 7 of the
 * operand is set when no waiting time follows and the next command comes at once. */
enum KdtCommand {
    KDT_CHANNEL = 70,
    KDT_TEMPO = 71,
    KDT_PITCH_BEND = 72,
    KDT_PROGRAM = 73,
    KDT_NOTE_OFF = 74, /* the last note; a waiting time follows */
    KDT_NOTE_OFF_NO_WAIT = 75, /* the next command comes at once */
    KDT_END_OF_TRACK = 127
};

/* MIDI notes, velocities and other event data occupy the low seven bits. */
enum MidiDataMask {
    MIDI_DATA_MASK = 0x7F, /* Extract a seven-bit value from a note or event data byte */
};

/* MIDI event readers separate the status marker, message group and channel. */
enum MidiStatusMask {
    MIDI_CHANNEL_MASK = 0xF, /* Select the channel in the low nibble of a MIDI or compact event */
    MIDI_STATUS_BIT = 0x80, /* Read a new status when set and reuse running status when clear */
    MIDI_STATUS_GROUP_MASK = 0xF0, /* Keep the message group and discard the channel for dispatch */
};

/* Switch controls turn on at a common MIDI data threshold. */
enum MidiSwitchThreshold {
    MIDI_SWITCH_ON_MIN = 0x40, /* Enable the selected switch for values in the upper half of its range */
};

#endif
