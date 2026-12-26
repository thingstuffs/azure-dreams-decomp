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
    motion->x.v += effect->drift_x;
    motion->y.v += motion->velocity_y.v;
    render_state->flags |= TAKO_TARGET_SHOT_ALIVE;
    scale = sprite->scale_y - 0x100;
    sprite->scale_x = sprite->scale_y = scale;
    if (scale < 0x201) {
        render_state->flags &= 0xFFFF & ~TAKO_TARGET_SHOT_ALIVE;
        NODE_MARK_REMOVE(effect);
    }
}
