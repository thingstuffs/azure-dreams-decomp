/* Record read at the offsets below; a member is named by its offset until its meaning is known. */
#ifndef REC_D_80082A38_H
#define REC_D_80082A38_H

#include "common.h"

typedef struct Rec_D_80082A38 {
    s8 unk_00;
    s8 unk_01;
    u8 pad_02[0x1];
    s8 unk_03;
    u8 pad_04[0xC];
    s32 unk_10;
    u8 pad_14[0x20];
    s32 unk_34;
    s32 unk_38;
    u8 pad_3C[0x60];
    s32 unk_9C;
    u8 pad_A0[0x68];
    s32 unk_108;
} Rec_D_80082A38;

#endif
