#include "engine/graphics/sprite_animation.h"
#include "common.h"
#include "slus/imports.h"
#include "dungeon/monster/glacier/projected_depth.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/monster/glacier.h"
#include "sdk/libgte.h"

#include "dungeon/effect/depth_projection_work.h"
#include "dungeon/effect/sprite/directional_depth_bias.h"

/* Show and animate the effect, sorting it by its depth against its reference position and facing; mark it for removal
 * when the animation ends. */
void apply_relative_projected_depth(GlacierProjectedDepthBody *effect, ObjectPosition *position,
                                    SpriteFrameState *sprite) {
    DepthProjectionWork work;
    s16 depth_delta;
    s32 depth_bias;
    ObjectPosition *base_position;

    work.position.vx = position->x.w.i;
    work.position.vy = position->y.w.i;
    work.position.vz = position->z.w.i;
    depth_delta = RotTransPers(&work.position, &work.screen_xy, &work.depth_cue, &work.gte_flag);
    base_position = effect->reference_position;
    work.position.vx = base_position->x.w.i;
    work.position.vy = base_position->y.w.i;
    work.position.vz = base_position->z.w.i;
    depth_delta -= RotTransPers(&work.position, &work.screen_xy, &work.depth_cue, &work.gte_flag);
    depth_bias = view_direction_depth_biases[VIEW_DIRECTION(effect->facing)] * 2;
    depth_delta += depth_bias;
    sprite->flags &= ~SPRITE_HIDDEN;
    sprite->depth_bias = depth_delta;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(effect);
    }
}
