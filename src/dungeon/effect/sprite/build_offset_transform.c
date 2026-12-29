#include "common.h"
#include "dungeon/effect/sprite.h"
#include "engine/scene.h"
#include "sdk/libgte.h"

/* Builds a transform with a fixed-point offset and passes it to the output helper.
 * BUG: the offset is shifted up by 12 bits, but the rotation reads Z from the lower half of the word, where the 0xA0
 * of the only caller leaves nothing. So the first light of Fire Shoot stands still for 16 updates where it should fly
 * outward and turn. */
void build_offset_transform(SVECTOR *angles, s32 offset, VECTOR *output) {
    MATRIX transform;
    s32 local_offset[2]; /* Packed SVECTOR, XY in the first word and Z in the second. */

    transform.t[0] = transform.t[1] = transform.t[2] = 0;
    local_offset[0] = 0;
    local_offset[1] = offset << 0xC;
    RotMatrix(angles, &transform);
    transform_vector_with_saved_matrix(&transform, local_offset, output);
}
