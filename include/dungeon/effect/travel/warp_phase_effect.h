#ifndef DUNGEON_EFFECT_TRAVEL_WARP_PHASE_EFFECT_H
#define DUNGEON_EFFECT_TRAVEL_WARP_PHASE_EFFECT_H

#include "common.h"
#include "shared/position_views.h"
#include "sdk/libgte_matrix.h"

/* Body allocated by create_warp_phase_effect and advanced by
 * spawn_warp_trails_then_flash_sprite. The caster's node is stored at body offset 8. */
typedef struct WarpPhaseEffectBody {
    u8 pad_00[0x8];
    struct ObjectNodeHeader *source_node; /* the caster's node: create_warp_phase_effect stores NODE_HEADER(caster) */
    u8 pad_0C[0x18];
    SVECTOR offset; /* from the caster's position to its attachment point */
    u16 phase;
    s16 initialized;
} WarpPhaseEffectBody;


extern FixedPosition3D warp_motion_target;

#endif
