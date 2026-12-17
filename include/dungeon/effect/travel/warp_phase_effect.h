#ifndef DUNGEON_EFFECT_TRAVEL_WARP_PHASE_EFFECT_H
#define DUNGEON_EFFECT_TRAVEL_WARP_PHASE_EFFECT_H

#include "common.h"

/* Body allocated by create_warp_phase_effect and advanced by
 * advance_effect_phases. The caster's node is stored at body offset 8. */
typedef struct WarpPhaseEffectBody {
    u8 pad_00[0x8];
    struct ObjectNodeHeader *source_node; /* the caster's node: create_warp_phase_effect stores NODE_HEADER(caster) */
    u8 pad_0C[0x18];
    u16 offset_x;
    u16 offset_y;
    s16 offset_z;
    u8 pad_2A[0x2];
    s16 phase;
    s16 initialized;
} WarpPhaseEffectBody;

typedef struct Coord {
    s16 unk0;
    s16 x;
    s16 unk4;
    s16 y;
    s16 unk8;
    s16 z;
} Coord;

extern Coord warp_motion_target;

#endif
