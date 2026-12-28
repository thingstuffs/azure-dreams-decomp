#include "dungeon/actor/textured_quad_batches_g00338.h"

/* Projects the position to the screen and computes its draw order depth, adding the sprite's frame_index to it. */
void project_position_to_screen(ObjectPosition *position, SpriteFrameState *sprite, QuadBatchScratch *scratch) {
    scratch->position.vx = position->x.w.i;
    scratch->position.vy = position->y.w.i;
    scratch->position.vz = position->z.w.i;
    scratch->order.word = RotTransPers(&scratch->position, &scratch->screen_origin.word, &scratch->depth_cue,
                                         &scratch->gte_flag) + sprite->frame_index;
}
