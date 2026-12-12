#include "dungeon/actor/textured_quad_batches_g00338.h"

/* Project the integer position, then apply the sprite's depth adjustment. */
void project_position_to_screen(ObjectPosition *position, SpriteFrameState *sprite, QuadBatchScratch *scratch) {
    void *screen_xy = &scratch->screen_origin;

    scratch->position.vx = position->x.w.i;
    scratch->position.vy = position->y.w.i;
    scratch->position.vz = position->z.w.i;
    scratch->unk_C0.depth = RotTransPers(&scratch->position, screen_xy, &scratch->depth_cue,
                                         &scratch->gte_flag) + sprite->frame_index;
}
