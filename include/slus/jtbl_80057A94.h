#ifndef SLUS_JTBL_80057A94_H
#define SLUS_JTBL_80057A94_H

/* Present C interface; historical filename and TU boundary remain inferred. */
#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/audio/spu.h"
#include "engine/audio/ram_block.h"


typedef struct {
    s32 type;
    s32 f4;
    s16 x;
    s16 y;
    s32 fc;
    s32 f10;
    s32 f14;
} S_80057A94_msg;

#endif
