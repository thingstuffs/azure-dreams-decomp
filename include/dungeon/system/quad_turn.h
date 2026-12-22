#ifndef DUNGEON_OVL_16B08_F6A8_H
#define DUNGEON_OVL_16B08_F6A8_H
#include "common.h"
#include "shared/scratchpad.h"
#include "sdk/libgte.h"
#include "shared/vector.h"
typedef struct ScratchQuad {
    u8 pad00[0x6C];
    ScreenPoint16 corners[4];
    ScratchQuadTurnOutput turn;
} ScratchQuad;
s32 check_scratch_quad_half_turn_gaps(ScratchQuad *scratch);
#endif
