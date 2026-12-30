#ifndef SHARED_VECTOR_H
#define SHARED_VECTOR_H
#include "common.h"

/* A signed screen point that is also moved as one word.
 * UNION: the GTE or a copy writes the corners of a SpriteQuadPacket as words, and the sprite renderers move and compare the halves;
 * build_elliptical_triangle_fan stores the halves of a fan's center and copies the word into its triangles;
 * draw_layered_wavy_object_strips stores and compares the halves of its screen box and reads the upper one from the word;
 * project_depth_strips_and_quads tests the halves of the projected points and copies the words into its packets;
 * update_viewport_transition stores the halves of the map viewport's corner and size, and create_viewport_transition_object
 * reads each as one word; queue_map_markers_with_black_background copies the corner of a rectangle into its fill packet as one
 * word and then moves y. */
typedef union PackedScreenPoint {
    s32 word;
    struct {
        s16 x;
        s16 y;
    } parts;
} PackedScreenPoint;

/* Three signed words used as coordinates or vectors in caller-owned storage.
 * This type supplies no allocation or common scale: read each producer for world/fixed-point units and lifetime. */
typedef struct IntVector3 {
    int x;
    int y;
    int z;
} IntVector3;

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

/* The GTE matrix, the short vector and the projected point are the Psy-Q MATRIX, SVECTOR and DVECTOR
 * (include/sdk/libgte_matrix.h). */
#include "sdk/libgte_matrix.h"

#endif
