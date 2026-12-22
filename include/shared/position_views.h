#ifndef SHARED_POSITION_VIEWS_H
#define SHARED_POSITION_VIEWS_H
#include "common.h"


/* Exact access views shared across registered binary consumers. */
/* Twelve-byte 16.16 position (x, y, z words) read by its signed integer halves at +2/+6/+A.  It views a position
 * the caller supplies, and it also types the standalone curved_trail_position and warp_motion_target globals,
 * whose integer halves the nine-effect launcher and the warp motion read and write. */
typedef struct FixedPosition3D {
    unsigned char pad_00[0x2]; /* fraction of X */
    short x; /* signed integer X component, in world units */
    unsigned char pad_04[0x2]; /* fraction of Y */
    short y; /* signed integer Y component, in world units */
    unsigned char pad_08[0x2]; /* fraction of Z */
    short z; /* signed integer height component, in world units */
} FixedPosition3D;

#endif
