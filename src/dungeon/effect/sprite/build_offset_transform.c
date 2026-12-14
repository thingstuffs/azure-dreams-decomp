#include "common.h"
#include "dungeon/effect/sprite.h"
#include "engine/scene.h"
#include "sdk/libgte.h"

/* Builds a transform with a fixed-point offset and passes it to the output helper. */
void build_offset_transform(SVECTOR *source, s32 offset, VECTOR *output) {
    MATRIX transform;
    s32 input[2]; /* Packed SVECTOR, XY in the first word and Z in the second. */

    transform.t[2] = 0;
    transform.t[1] = 0;
    transform.t[0] = 0;
    input[0] = 0;
    input[1] = offset << 0xC;
    RotMatrix(source, &transform);
    transform_vector_with_saved_matrix(&transform, input, output);
}
