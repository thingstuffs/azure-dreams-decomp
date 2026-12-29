#ifndef SLUS_AUDIO_SEQUENCE_STATE_DATA_H
#define SLUS_AUDIO_SEQUENCE_STATE_DATA_H

#include "common.h"

/* Resident count at 0x800869B4 and mode at 0x800869B8.
 * Their next link-map symbols are 0x800869B8 and 0x800869C0. */
extern u32 audio_sequence_track_count;
extern s32 audio_sequence_multitrack_mode;
/* Resident timing word at 0x800869A8; the mapped extent is not established. */
extern u32 audio_sequence_timing_division;

/* audio_sequence_timing_division selects tick and delay scaling by pulses per quarter note. */
enum SequenceTimingDivision {
    SEQ_HALF_STEP_24_PPQN = 0x18, /* Halve the tick step at 24 pulses per quarter note */
    SEQ_QUARTER_STEP_30_PPQN = 0x1E, /* Quarter the tick step at 30 pulses per quarter note */
    SEQ_SCALE_DELAY_48_PPQN = 0x30, /* Multiply delays by ten, add the carried remainder and divide by four */
    SEQ_HALF_STEP_60_PPQN = 0x3C, /* Halve the tick step at 60 pulses per quarter note */
    SEQ_SCALE_DELAY_96_PPQN = 0x60, /* Multiply delays by five, add the carried remainder and divide by four */
    SEQ_HALF_DELAY_192_PPQN = 0xC0, /* Halve event delays and carry the remainder at 192 pulses per quarter note */
    SEQ_HALF_DELAY_240_PPQN = 0xF0, /* Halve event delays and carry the remainder at 240 pulses per quarter note */
    /* Divide delays by three and discard the remainder at 288 pulses per quarter note */
    SEQ_THIRD_DELAY_288_PPQN = 0x120,
    /* Divide delays by three and discard the remainder at 360 pulses per quarter note */
    SEQ_THIRD_DELAY_360_PPQN = 0x168,
    /* Quarter event delays and carry the remainder at 384 pulses per quarter note */
    SEQ_QUARTER_DELAY_384_PPQN = 0x180,
    SEQ_QUARTER_DELAY_480_PPQN = 0x1E0, /* Quarter delays with carry and run ten track ticks per guarded update */
    /* Divide event delays by eight and carry the remainder at 768 pulses per quarter note */
    SEQ_EIGHTH_DELAY_768_PPQN = 0x300,
    /* Divide event delays by eight and carry the remainder at 960 pulses per quarter note */
    SEQ_EIGHTH_DELAY_960_PPQN = 0x3C0,
};

/* audio_sequence_multitrack_mode selects per-track or shared loop handling. */
enum SequenceTrackMode {
    SEQUENCE_SINGLE_TRACK = 0, /* Scan one end marker and keep loop positions on the current track */
    SEQUENCE_MULTI_TRACK = 1, /* Save and restore all tracks together at a loop marker */
};

#endif
