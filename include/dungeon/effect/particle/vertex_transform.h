#ifndef DUNGEON_EFFECT_PARTICLE_VERTEX_TRANSFORM_H
#define DUNGEON_EFFECT_PARTICLE_VERTEX_TRANSFORM_H

#include "sdk/libgte_matrix.h"

/* Stack request consumed by the transform. The vertex arrays may alias. */
typedef struct VertexTransformRequest {
    SVECTOR *source;
    SVECTOR *destination;
    SVECTOR rotation;
    SVECTOR translation;
    short count;
    unsigned short rotation_mode;
} VertexTransformRequest;

/* VertexTransformRequest.rotation_mode selects how transform_rotated_vertices prepares the matrix. */
enum VertexRotationMode {
    VERTEX_ROT_MATRIX = 0, /* Build the rotation from the supplied angles with RotMatrix */
    VERTEX_ROT_X_THEN_Y_THEN_Z = 1, /* Start from identity and apply the X, Y and Z rotations in order */
    VERTEX_ROT_SKIP_INIT = 0x8000, /* Skip rotation setup and pass the untouched rotation entries to SetRotMatrix */
};

void transform_rotated_vertices(void *request);

#endif
