#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "town/scene/effect.h"
#include "town/scene/score_sprite_data.h"
#include "town/data.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Advance motion and reduce scale, marking the effect complete at the scale threshold. */
void old_tako_drift_and_shrink_effect(TakoHitSparkBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 next_scale;
    TakoChildBody *target;

    target = effect->target;
    position->x.v += effect->drift_x;
    position->y.v += position->velocity_y.v;
    target->flags |= TAKO_TARGET_SHOT_ALIVE;
    next_scale = sprite->scale_y - 0x100;
    sprite->scale_x = next_scale;
    sprite->scale_y = next_scale;
    if (sprite->scale_x < 0x201U) {
        target->flags &= 0xFFFF & ~TAKO_TARGET_SHOT_ALIVE;
        NODE_SET_REMOVE(effect);
        scene_object_flags |= OBJECT_REMOVE_PENDING;
    }
}
