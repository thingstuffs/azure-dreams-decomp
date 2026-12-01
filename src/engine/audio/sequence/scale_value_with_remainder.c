#include "common.h"
#include "slus/audio_sequence_state_data.h"
#include "engine/audio/sequence.h"



/*
 * Scales the value according to audio_sequence_timing_division, carrying low-bit remainders for
 * division by 2, 4, or 8; division by 3 discards the remainder.
 */
void scale_value_with_remainder(SequenceTrack *state) {
    switch (audio_sequence_timing_division[0]) {
    case 0x30:
    {
        state->unk_10 *= 10;
        state->unk_10 += state->unk_40;
        state->unk_40 = state->unk_10 & 3;
        state->unk_10 /= 4;
        break;
    }
    case 0x60:
    {
        state->unk_10 *= 5;
        state->unk_10 += state->unk_40;
        state->unk_40 = state->unk_10 & 3;
        state->unk_10 /= 4;
        break;
    }
    case 0xC0:
    case 0xF0:
    {
        state->unk_10 += state->unk_40;
        state->unk_40 = state->unk_10 & 1;
        state->unk_10 /= 2;
        break;
    }
    case 0x120:
    case 0x168:
    {
        state->unk_10 /= 3;
        return;
    }
    case 0x1E0:
    case 0x180:
    {
        state->unk_10 += state->unk_40;
        state->unk_40 = state->unk_10 & 3;
        state->unk_10 /= 4;
        break;
    }
    case 0x300:
    case 0x3C0:
    {
        state->unk_10 += state->unk_40;
        state->unk_40 = state->unk_10 & 7;
        state->unk_10 /= 8;
        break;
    }
    }
}
