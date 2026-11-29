#include "dungeon/effect/particle/vertex_transform.h"
#include "sdk/libgte.h"
#ifndef DUNGEON_OVL_7E67B800_H
#define DUNGEON_OVL_7E67B800_H
#include "common.h"
#include "m2c_compat.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"
#include "sdk/libgpu.h"
#include "dungeon/effect/sprite.h"
typedef struct Row_81989558_S_80024D58_RingParam {
    u8 pad_00[0x10];
    u16 unk_10;
    u16 unk_12;
} Row_81989558_S_80024D58_RingParam;   /* ring_params entry (6 bytes apart) in func_80024D58 */

typedef struct Row_81989558_S_80024D58_Pair {
    s32 unk_00;
    s32 unk_04;
} Row_81989558_S_80024D58_Pair;   /* r1 / r1b in func_80024D58 */

typedef struct GridSurfaceProjection {
    VertexTransformRequest transform;
    u8 pad_1C[4];
    s32 perspective;
    s32 clip_flags;
} GridSurfaceProjection;

typedef struct GridSurfaceWorkspace {
    SVECTOR source[16];
    SVECTOR rotated[16];
    s32 screen[16][16];
    GridSurfaceProjection projection;
} GridSurfaceWorkspace;

/* Address of cell (row, col) of the 16 x 16 grid of 4-byte points. */
static __inline__ u8 *grid_cell(u8 *grid, s32 row, s32 col)
{
    grid += row << 6;
    col <<= 2;
    return grid + col;
}

/* Build a textured quad grid for each object in the linked list. */


s32 render_rotated_grid_surface(DirectionalGridEffectBody *node);
#endif
