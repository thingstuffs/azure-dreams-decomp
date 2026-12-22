#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
#include "town/minigame.h"
#include "town/minigame/tako_child_body.h"

/* Advance effect motion and shrink its scale, marking completion at the threshold. */
void drift_and_shrink_reaction_effect(TakoHitSparkBody *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    u16 scale;
    TakoChildBody *render_state;

    render_state = effect->target;
    motion->x.v = (s32) (motion->x.v + effect->drift_x);
    motion->y.v = (s32) (motion->y.v + motion->velocity_y.v);
    render_state->flags |= 1;
    scale = sprite->scale_y - 0x100;
    sprite->scale_x = sprite->scale_y = scale;
    if ((u32) (scale & 0xFFFF) < 0x201U) {
        render_state->flags &= 0xFFFE;
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
