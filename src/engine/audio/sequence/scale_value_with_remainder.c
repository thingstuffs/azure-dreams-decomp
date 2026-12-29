#include "common.h"
#include "slus/audio_sequence_state_data.h"
#include "engine/audio/sequence.h"



/*
 * Scales the value according to audio_sequence_timing_division, carrying low-bit remainders for
 * division by 2, 4, or 8; division by 3 discards the remainder.
 */
void scale_value_with_remainder(SequenceTrack *track) {
    switch (audio_sequence_timing_division) {
    case SEQ_SCALE_DELAY_48_PPQN:
    {
        track->delay_ticks *= 10;
        track->delay_ticks += track->delay_remainder;
        track->delay_remainder = track->delay_ticks & 3;
        track->delay_ticks /= 4;
        break;
    }
    case SEQ_SCALE_DELAY_96_PPQN:
    {
        track->delay_ticks *= 5;
        track->delay_ticks += track->delay_remainder;
        track->delay_remainder = track->delay_ticks & 3;
        track->delay_ticks /= 4;
        break;
    }
    case SEQ_HALF_DELAY_192_PPQN:
    case SEQ_HALF_DELAY_240_PPQN:
    {
        track->delay_ticks += track->delay_remainder;
        track->delay_remainder = track->delay_ticks & 1;
        track->delay_ticks /= 2;
        break;
    }
    case SEQ_THIRD_DELAY_288_PPQN:
    case SEQ_THIRD_DELAY_360_PPQN:
    {
        track->delay_ticks /= 3;
        return;
    }
    case SEQ_QUARTER_DELAY_480_PPQN:
    case SEQ_QUARTER_DELAY_384_PPQN:
    {
        track->delay_ticks += track->delay_remainder;
        track->delay_remainder = track->delay_ticks & 3;
        track->delay_ticks /= 4;
        break;
    }
    case SEQ_EIGHTH_DELAY_768_PPQN:
    case SEQ_EIGHTH_DELAY_960_PPQN:
    {
        track->delay_ticks += track->delay_remainder;
        track->delay_remainder = track->delay_ticks & 7;
        track->delay_ticks /= 8;
        break;
    }
    }
}
