#include "common.h"
#include "slus/audio_sequence_state_data.h"
#include "engine/audio/sequence.h"



/*
 * Scales the value according to audio_sequence_timing_division, carrying low-bit remainders for
 * division by 2, 4, or 8; division by 3 discards the remainder.
 */
void scale_value_with_remainder(SequenceTrack *track) {
    switch (audio_sequence_timing_division) {
    case 0x30:
    {
        track->delay_ticks *= 10;
        track->delay_ticks += track->delay_remainder;
        track->delay_remainder = track->delay_ticks & 3;
        track->delay_ticks /= 4;
        break;
    }
    case 0x60:
    {
        track->delay_ticks *= 5;
        track->delay_ticks += track->delay_remainder;
        track->delay_remainder = track->delay_ticks & 3;
        track->delay_ticks /= 4;
        break;
    }
    case 0xC0:
    case 0xF0:
    {
        track->delay_ticks += track->delay_remainder;
        track->delay_remainder = track->delay_ticks & 1;
        track->delay_ticks /= 2;
        break;
    }
    case 0x120:
    case 0x168:
    {
        track->delay_ticks /= 3;
        return;
    }
    case 0x1E0:
    case 0x180:
    {
        track->delay_ticks += track->delay_remainder;
        track->delay_remainder = track->delay_ticks & 3;
        track->delay_ticks /= 4;
        break;
    }
    case 0x300:
    case 0x3C0:
    {
        track->delay_ticks += track->delay_remainder;
        track->delay_remainder = track->delay_ticks & 7;
        track->delay_ticks /= 8;
        break;
    }
    }
}
