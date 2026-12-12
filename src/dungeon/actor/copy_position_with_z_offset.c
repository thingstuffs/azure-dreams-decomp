#include "dungeon/actor/textured_quad_batches_g00338.h"

/* The unprojected mode takes screen coordinates directly from the position. */
void copy_position_with_z_offset(ObjectPosition *position, SpriteFrameState *sprite, QuadBatchScratch *scratch) {
    scratch->screen_origin.x = position->x.w.i;
    scratch->screen_origin.y = position->y.w.i;
    scratch->unk_C0.depth = position->z.w.i + sprite->frame_index;
}
