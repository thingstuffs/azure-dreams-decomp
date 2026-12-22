/* Record read at the offsets below; a member is named by its offset until its meaning is known. */
#ifndef REC_D_80100B70_H
#define REC_D_80100B70_H

#include "common.h"

typedef struct Rec_D_80100B70 {
    u8 pad_00[0x10];
    s16 unk_10;
    u16 unk_12;
    u8 pad_14[0x5A];
    u16 unk_6E;
} Rec_D_80100B70;

#endif
