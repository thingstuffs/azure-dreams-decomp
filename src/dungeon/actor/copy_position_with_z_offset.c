#include "dungeon/actor/textured_quad_batches_g00338.h"

/* The unprojected mode takes screen coordinates directly from the position. */
void copy_position_with_z_offset(ObjectPosition *position, SpriteFrameState *sprite, QuadBatchScratch *scratch) {
    scratch->screen_origin.point.x = position->x.w.i;
    scratch->screen_origin.point.y = position->y.w.i;
    scratch->order.word = position->z.w.i + sprite->frame_index;
}
