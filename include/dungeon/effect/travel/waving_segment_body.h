#ifndef DUNGEON_EFFECT_TRAVEL_WAVING_SEGMENT_BODY_H
#define DUNGEON_EFFECT_TRAVEL_WAVING_SEGMENT_BODY_H

#include "common.h"

/* Body of the waving segment effect: create_positioned_linked_mesh_effect fills it and installs
 * animate_waving_point_pair_and_fade, which swings a pair of segment endpoints around the origin while the
 * green intensity fades over ticks_left. */
typedef struct WavingSegmentEffectBody {
    /* 0x00 */ u8 unk_00;
    /* 0x01 */ s8 unk_01;
    /* 0x02 */ s8 unk_02;
    /* 0x03 */ s8 unk_03;
    /* 0x04 */ s32 unk_04;
    /* 0x08 */ u8 pad_08[0x2];
    /* 0x0A */ s8 unk_0A;
    /* 0x0B */ s8 unk_0B;
    /* 0x0C */ u8 pad_0C[0x10];
    /* 0x1C */ s16 origin_x;
    /* 0x1E */ s16 origin_y;
    /* 0x20 */ s16 origin_z;
    /* 0x22 */ u8 pad_22[0xE];
    /* 0x30 */ s16 ticks_left;
    /* 0x32 */ u8 pad_32[0x2];
    /* 0x34 */ u16 elapsed_ticks;
    /* 0x36 */ s16 angle;
    /* 0x38 */ s16 wave_phase;
    /* 0x3A */ u8 pad_3A[0x4];
    /* 0x3E */ s16 wave_radius;
    /* 0x40 */ s16 segment_length;
} WavingSegmentEffectBody;

#endif
