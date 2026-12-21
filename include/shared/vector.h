#ifndef SHARED_VECTOR_H
#define SHARED_VECTOR_H
#include "common.h"


/* Exact access views shared across registered binary consumers. */
/* Two signed screen components used for ellipse triangle vertices. */
typedef struct ScreenPoint16 {
    short vx;
    short vy;
} ScreenPoint16;

/* Three signed words used as coordinates or vectors in caller-owned storage.
 * This type supplies no allocation or common scale: read each producer for world/fixed-point units and lifetime. */
typedef struct IntVector3 {
    int x;
    int y;
    int z;
} IntVector3;

/* Two signed words in the angle record rooted at D_80100D60. */
typedef struct PositionRotationPair { short angle_fraction; short angle; } PositionRotationPair;

/* Signed two-coordinate value used by interpolation and grid callers. */
typedef struct SignedPair16 {
    short x;
    short y;
} SignedPair16;

/* The two components are read as unsigned halves. Each user supplies its own scale. */
typedef struct UnsignedPair16 {
    u16 x;
    u16 y;
} UnsignedPair16;

/* The GTE matrix and short vector are the Psy-Q MATRIX and SVECTOR (include/sdk/libgte_matrix.h). */
#include "sdk/libgte_matrix.h"

/* Orientation results reused as indexed distances in movement scratch storage. */
/* UNION: create_large_animation_effect clears the three distance words of the local and passes the same
 * storage as the orientation the resolver fills; update_orbit_ring_spell reads the resolved orientation and
 * then stores absolute distances into the same local. */
typedef union GteOffset {
    SVECTOR orientation;
    u16 distance[4]; /* BYTES: retain unsigned indexed halfword loads. */
} GteOffset;

#endif
